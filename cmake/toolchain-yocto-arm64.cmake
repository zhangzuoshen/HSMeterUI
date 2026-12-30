# Usage: source oe-init-build-env, then bitbake buildtools-tarball / meta-toolchain,
# source the SDK environment and pass -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-yocto-arm64.cmake
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(TOOLCHAIN_SYSROOT "$ENV{SDKTARGETSYSROOT}" CACHE PATH "Yocto target sysroot")
set(CMAKE_C_COMPILER   "$ENV{CC}")
set(CMAKE_CXX_COMPILER "$ENV{CXX}")

set(CMAKE_FIND_ROOT_PATH "${TOOLCHAIN_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# qmlcachegen / qmltyperegistrar / moc must be host binaries
set(QT_HOST_PATH "$ENV{QT_HOST_PATH}" CACHE PATH "Host Qt6 install")
set(Qt6_DIR "${TOOLCHAIN_SYSROOT}/usr/lib/cmake/Qt6" CACHE PATH "Target Qt6 CMake dir")
