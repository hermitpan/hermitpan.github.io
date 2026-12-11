---
title: "CMake 交叉编译 C/C++：库装了，为什么还是找不到"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "cmake-cross-build-arm"
weight: 75
description: "用 toolchain 文件、sysroot 和 pkg-config 把目标头文件与库串起来。"
summary: "用 toolchain 文件、sysroot 和 pkg-config 把目标头文件与库串起来。"
categories: ["Linux","嵌入式系统"]
tags: ["CMake","C","C++","pkg-config"]
toc: true
---

## 先让 CMake 知道在为谁编

SDK 的 gcc 可运行、sysroot 也存在，但 CMake 还是可能找到开发机的库。先把目标系统、编译器和根路径写进 toolchain 文件。下面以 AArch64 Linux SDK 为例，把两个绝对路径换成自己的，C++ 编译器与 C 编译器取同一套 SDK：

```cmake
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER /opt/board-sdk/bin/aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER /opt/board-sdk/bin/aarch64-linux-gnu-g++)
set(CMAKE_SYSROOT /opt/board-sdk/sysroot)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
```

程序生成器、`pkg-config` 和 Python 在开发机运行，所以 `PROGRAM NEVER`。目标库、头文件和包配置从目标树找。ARM32 项目将处理器、编译器和 sysroot 一起切换。厂商或 Yocto 已交付 CMake toolchain 配置时优先用它，别覆盖 SDK 配好的架构、sysroot 和 ABI 选项。[CMake 工具链手册](https://cmake.org/cmake/help/latest/manual/cmake-toolchains.7.html)

## 接一个真实的目标库试试看

先确认板卡 SDK 有 zlib 的开发文件，项目中放下面的 `CMakeLists.txt`：

```cmake
cmake_minimum_required(VERSION 3.16)
project(boardprobe LANGUAGES CXX)
find_package(ZLIB REQUIRED)
add_executable(boardprobe main.cpp)
target_link_libraries(boardprobe PRIVATE ZLIB::ZLIB)
```

```cpp
#include <cstdio>
#include <zlib.h>

int main()
{
    std::puts(zlibVersion());
    return 0;
}
```

```sh
cmake -S . -B out-aarch64 -DCMAKE_TOOLCHAIN_FILE="$PWD/arm-linux.cmake"
cmake --build out-aarch64 --verbose
file out-aarch64/boardprobe
readelf -d out-aarch64/boardprobe | grep NEEDED
```

动态链接时，预期 `NEEDED` 里有 zlib 对应的 SONAME（常见 `libz.so.1`）；静态链接的结果不一样。链接行不要带入主机的 x86_64 库。把程序和配套运行依赖部署到实验板的应用目录测试，预期输出 zlib 版本。详见 [ABI 核对步骤](../embedded-cross-toolchain-abi/)。

## 遇到 pkg-config，先认它查的哪套 .pc

有些工程通过 pkg-config 取依赖。优先用 SDK 的 wrapper，或手动把 `PKG_CONFIG_LIBDIR` 限定在目标 SDK 的 `pkgconfig` 目录；例如下例是含 GNU multiarch 路径的 sysroot，按实际找到的 `.pc` 位置调整：

```sh
export SDK_SYSROOT=/opt/board-sdk/sysroot
export PKG_CONFIG_SYSROOT_DIR="$SDK_SYSROOT"
export PKG_CONFIG_LIBDIR="$SDK_SYSROOT/usr/lib/aarch64-linux-gnu/pkgconfig:$SDK_SYSROOT/usr/lib/pkgconfig:$SDK_SYSROOT/usr/share/pkgconfig"
unset PKG_CONFIG_PATH
pkg-config --variable=pcfiledir zlib
pkg-config --cflags --libs zlib
```

找不到包就回到 SDK 安装开发文件，别临时把开发机的 `/usr/lib/pkgconfig` 填进去。每种工具链使用一个新的构建目录。配置阶段如果要执行目标程序（`try_run`），按项目文档用板上实跑结果或配置匹配的模拟器，也可将该探测移到部署测试阶段。

[回到系统方案选型总览](../embedded-linux-build-overview/)
