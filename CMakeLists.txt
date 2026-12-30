cmake_minimum_required(VERSION 3.16)
project(HSMeterUI VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Quick Qml ShaderTools)
find_package(Qt6 OPTIONAL_COMPONENTS LinguistTools)
qt_standard_project_setup(REQUIRES 6.10)

qt_add_executable(hsmeter
    src/main.cpp
    src/Simulator.h
    src/Simulator.cpp
    src/VehicleData.h
)

# Compiles Vulkan-style GLSL to .qsb (SPIR-V + GLSL ES 300 + GLSL 150)
qt_add_shaders(hsmeter lane_shaders
    PREFIX "/"
    GLSL "300 es,150"
    NOHLSL
    NOMSL
    BATCHABLE
    FILES
        shaders/lane.vert
        shaders/lane.frag
)

qt_add_qml_module(hsmeter
    URI HSMeterUI
    VERSION 1.0
    SOURCES
        src/InstrumentModel.h
        src/InstrumentModel.cpp
        src/LaneLineItem.h
        src/LaneLineItem.cpp
    QML_FILES
        qml/Main.qml
        qml/Gauge.qml
        qml/LaneAssistView.qml
)

target_link_libraries(hsmeter PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Qml
)
target_include_directories(hsmeter PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(Qt6LinguistTools_FOUND)
    qt_add_translations(hsmeter TS_FILES i18n/hsmeter_zh_CN.ts)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm")
    target_compile_definitions(hsmeter PRIVATE HS_TARGET_EMBEDDED=1)
endif()

install(TARGETS hsmeter RUNTIME DESTINATION bin)
