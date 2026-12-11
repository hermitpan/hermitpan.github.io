---
title: "Ubuntu、Debian 和板卡镜像：开发机与板子要分开"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "ubuntu-debian-embedded-linux"
weight: 71
description: "分清开发机、目标板 rootfs、板级启动组件和 Ubuntu/Debian 用户态。"
summary: "分清开发机、目标板 rootfs、板级启动组件和 Ubuntu/Debian 用户态。"
categories: ["Linux","嵌入式系统"]
tags: ["Ubuntu","Debian","rootfs"]
toc: true
---

## 一台 Ubuntu 开发机，可以给不同 Linux 板编程序

开发机负责跑编译器、Git、CMake、SDK 脚本和镜像打包工具。它可以是 Ubuntu x86_64，板子可以是 RK3588 上的 Debian，也可以是 RK3506 上的 Buildroot。先查板商 SDK 指定的主机版本。用 WSL 或容器编以前确认大小写、符号链接、文件权限和 USB 工具；编译和接 USB 烧录是两件事，后者通常跟板商要求走。

```sh
uname -m
uname -r
cat /etc/os-release
```

例如 PC 报 `x86_64`，RK3588 板报 `aarch64`，这就需要目标为 AArch64 的编译器。`/etc/os-release` 认的是用户态发行版，`uname -r` 认的是当前内核。厂商 Debian 镜像可以带厂商内核，包名写着 Debian 并不代表运行的是未经改动的 Debian 内核。Debian 的 ARM 端口也区分 arm64 和 armhf。[Debian ARM 端口说明](https://www.debian.org/ports/arm/)

## 官网的通用 ISO 和板卡镜像差在哪儿

板卡启动路径涉及 Boot ROM、DDR 初始化、bootloader、设备树和分区布局。通用 rootfs 可以移植，前提是已有适配这块板的启动组件。第一次只用板商注明支持自己板型、存储介质和屏幕配置的镜像，别把同款 SoC 的另一块板当成等价品。见 [BSP 启动链笔记](../embedded-linux-bsp-boot-dtb/)。

选一台有网络的实验板，按镜像实际包管理器办。Debian/Ubuntu 可以用 `apt` 安装用户态工具，软件源可用时先装小工具验证架构，例如 `sudo apt install file binutils`。如果 `apt` 提示找不到包，先查源、日期、DNS 和根分区可写状态。纯 Buildroot 镜像一般从构建配置把工具打进去。不要把调试工具的存在作为量产镜像的默认前提。

## 板上能编，项目还是要留一份可复现的环境

有完整开发包的板上可以原生编一个 `hello` 跑通流程。项目开始依赖 Qt、OpenSSL 或厂商媒体库后，我会把板商 SDK 的主机系统、工具链版本、sysroot、库版本和构建命令放在同一份记录里。发版程序需要确认和目标镜像同一个 ABI。开发机上 `apt` 装的 x86_64 库只能给主机程序使用，[应用交叉构建](../cmake-cross-build-arm/) 再从目标 sysroot 找库。

[回到系统方案选型总览](../embedded-linux-build-overview/)
