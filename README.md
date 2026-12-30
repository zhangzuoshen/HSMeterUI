# HSMeterUI — Qt 6.12.1 车载仪表

基于 Qt 6.12.1 / C++17 / QML / CMake 的嵌入式车载仪表最小可运行工程，同时支持 Ubuntu 本地运行与 Yocto ARM64 交叉编译。

## 功能

- 基础仪表：车速、转速、挡位、里程、油量、水温；
- 告警与状态图标（低油量、水温高、偏离预警、限速、传感器/系统故障、接管提示；ABS / ESP / CRUISE / LANE / LIGHT）、时间显示；
- 中央车道辅助区域：车道线（实线/虚线、弯道、远端渐隐）、自车位置、横向偏移、曲率、置信度与辅助驾驶状态；
- 六种车道状态：识别中、正常、弱识别、丢失、故障、接管提示；
- 日夜模式、中英文切换、分辨率自适应；
- 高频数据复用顶点缓冲，异常数据过滤与超时降级，不会崩溃或跳变。

## 工程结构

```
HSMeterUI/
├── CMakeLists.txt                  # qt_add_qml_module / qt_add_shaders / qt_add_translations
├── cmake/toolchain-yocto-arm64.cmake
├── src/
│   ├── VehicleData.h               # Raw/Lane 数据结构、告警位、超时常量、单调时钟
│   ├── InstrumentModel.h/.cpp      # 数据接收、校验、滤波、状态判断、降级、QML 属性
│   ├── Simulator.h/.cpp            # 20Hz 模拟数据与 6 种场景
│   ├── LaneLineItem.h/.cpp         # QQuickItem + QSGGeometryNode + 自定义 Shader
│   └── main.cpp                    # RHI/MSAA、翻译与语言切换、QML 加载
├── qml/
│   ├── Main.qml                    # 布局、主题、图标、时间、快捷键与场景按钮
│   ├── Gauge.qml                   # Canvas 仪表盘
│   └── LaneAssistView.qml          # 中央车道辅助显示
├── shaders/
│   ├── lane.vert                   # Vulkan 风格 GLSL，qsb 编译为 .qsb
│   └── lane.frag                   # 实/虚线、渐隐、边缘与虚线解析抗锯齿
└── i18n/hsmeter_zh_CN.ts           # 中文翻译（英文为源语言）
```

分层职责：C++ 只负责数据接收/校验/滤波/状态判断；QML 负责布局/主题/动画/提示；OpenGL 场景图节点只负责车道线绘制。`LaneLineItem` 通过 `QMutex` 拷贝 `LaneFrame` 到渲染线程，QML 线程不直接访问 QSG 对象。

## 数据与渲染设计

- `RawVehicleFrame` / `RawLaneFrame` → `InstrumentModel::applyRaw()`：非有限值、超范围帧拒绝并置 `WarningSensorFault`；EMA 滤波（车速 τ=0.08s、转速 τ=0.12s、曲率/偏移 τ=0.15s）；车道点列剔除 NaN/Inf、z 越界、z 非递增、|x|>8m 的离群点，并按物理距离 `z` 插值做逐帧平滑（与点列数量/采样分布解耦，状态切换时重置平滑历史）；状态颜色与置信度在 0.12s 内平滑过渡，避免「识别中→正常」等切换出现道路撕裂或闪跳；车道数据 300ms 超时降级为 `Lost`，数据恢复后自动回到正常状态。
- 状态颜色由 C++ 模型给出（`laneColor` 供 QML，`LaneFrame::color` 供 OpenGL）：识别中蓝灰、正常绿、弱识别琥珀、丢失透明、故障红、接管橙红。
- 渲染层一次性分配固定容量 `QSGGeometry`（4 线 × 96 点 × 2 顶点 = 768 顶点，`StreamPattern`），每帧原地改写顶点/索引并调用 `setVertexCount()` / `setIndexCount()`（Qt ≥ 6.10），不重建节点或缓冲。
- 顶点属性：`a_position`、 `a_meta = (t, 带符号距离)`（负值表示虚线，绝对值为米制距离）、`a_edge = (±1, 真实半宽 px)`。std140 UBO 共 112 字节：`qt_Matrix(64) + qt_Opacity(4) + pad(12) + color(16) + params(16)`。
- 抗锯齿：顶点带两侧各外扩 1.5px 衬边，片元用 `smoothstep` 生成约 1px 边缘覆盖；虚线端头用 `fwidth()` 做软过渡；模拟点列近端二次加密；默认 4x MSAA。
- 日志分类与键值格式：`Q_LOGGING_CATEGORY(lcInstrument, "hsmeter.instrument")`，输出示例：
  ```
  hsmeter.instrument: [Instrument][INFO] speed= 85 rpm= 2541 gear= 4 laneStatus= 1 confidence= 92
  ```
  其他分类：`hsmeter.simulator`、`hsmeter.app`。

## 环境要求

- Qt 6.12.1（需组件 `Core Gui Quick Qml ShaderTools`，可选 `LinguistTools` 用于翻译）
- CMake ≥ 3.16，C++17 编译器
- Ubuntu 24.04 本地运行：X11（`xcb`）或 Wayland；OpenGL/OpenGL ES
- 目标板：Yocto ARM64 SDK（`qt6-base`、`qt6-quick`、`qt6-qtshadertools`、`qt6-tools-native`）

## Ubuntu 本地构建与运行

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.12.1/gcc_64 -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)

cd build
HS_LANG=zh_CN QT_LOGGING_RULES="hsmeter.*=true" ./hsmeter
```

可选环境变量：

| 变量 | 说明 |
|---|---|
| `QT_QPA_PLATFORM` | `xcb` 或 `wayland`；默认按 Qt 平台插件选择 |
| `QSG_RHI_BACKEND` | 未设置时 `main.cpp` 默认 `opengl`（Wayland/EGLFS 场景） |
| `HS_MSAA` | 默认 `4`，低端 GLES 可设 `0` 关闭（着色器抗锯齿仍生效） |
| `HS_LANG` | `zh_CN` 加载中文；`en_US` 或不设置为英文源文案 |
| `QT_LOGGING_RULES` | 如 `hsmeter.*=true`，或 `qt.scenegraph.general=true` 查看 MSAA 采样数 |

界面交互：底部按钮或数字键 `1`–`6` 切换模拟场景，`N` 日夜切换，`L` 中英切换，`Esc` 退出。

| 按键/场景 | `statusCode` | `LaneStatus` | 说明 |
|---|---|---|---|
| `1` | 1 | Normal | 正常识别，置信度 ~93% |
| `2` | 2 | Weak | 弱识别，置信度 45%，注入离群点验证过滤 |
| `3` | 3 | Lost | 时间戳置 0，触发 300ms 超时降级 |
| `4` | 4 | Fault | 系统故障，清空车道线 |
| `5` | 5 | Takeover | 接管提示，横向偏移 1.7m，置 LDW 告警 |
| `6` | 0 | Detecting | 识别中，低置信度淡蓝线 |

## Yocto ARM64 交叉编译

在已 source Yocto SDK 环境的终端中：

```bash
cmake -S . -B build-yocto \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-yocto-arm64.cmake \
  -DQT_HOST_PATH=/path/to/host/qt6 \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-yocto -j$(nproc)
```

目标板运行（Wayland 或 EGLFS）：

```bash
QT_QPA_PLATFORM=wayland QSG_RHI_BACKEND=opengl QT_OPENGL=egl HS_LANG=zh_CN /usr/bin/hsmeter
# 或
QT_QPA_PLATFORM=eglfs QSG_RHI_BACKEND=opengl QT_OPENGL=egl HS_LANG=zh_CN /usr/bin/hsmeter
```

嵌入式部署注意事项：

- **Wayland / EGL/GLES**：`main.cpp` 在未设置 `QSG_RHI_BACKEND` 时默认 `opengl`，使 Qt Quick 使用 OpenGL ES RHI；目标板需对应 `mesa`/`libgles` 与 EGL 插件。
- **QML 类型注册**：`InstrumentModel`、`Simulator`、`LaneLineItem` 使用 `QML_ELEMENT`，由 `qt_add_qml_module` 自动生成 `qmltyperegistrations`；QML 通过 `import HSMeterUI` 使用，无需手动 `qmlRegisterType`。
- **资源路径**：QML 由 `engine.loadFromModule("HSMeterUI", "Main")` 从 qrc 加载；`.qsb` 位于 `:/shaders/lane.vert.qsb`、`:/shaders/lane.frag.qsb`（`qt_add_shaders` 的 `PREFIX "/"` 加上源文件相对路径）；翻译位于 `:/i18n/hsmeter_zh_CN.qm`。
- **QML Cache**：`qmlcachegen` 在构建期把 QML 缓存编入二进制，只读 rootfs 无需运行时写缓存目录；若交叉编译 host 工具不可用，可在 `qt_add_qml_module` 加 `NO_CACHEGEN`。
- **Toolchain**：`cmake/toolchain-yocto-arm64.cmake` 使用 `$ENV{SDKTARGETSYSROOT}`、`$ENV{CC}`、`$ENV{CXX}`，`QT_HOST_PATH` 指向 host 侧 `qmlcachegen`/`qmltyperegistrar`/`qsb` 所在的 Qt 安装。

## 后续扩展

接入真实 CAN / SOME-IP 数据源替换 `Simulator`，在 `InstrumentModel::applyRaw()` 中扩展校验策略与故障降级规则；车道线可增加更多车道、路沿与箭头等元素（复用同一 `LaneLineItem` 顶点缓冲并按线类型扩展属性）。
