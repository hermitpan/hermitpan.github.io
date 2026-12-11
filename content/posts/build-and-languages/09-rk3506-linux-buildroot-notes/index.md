---
title: "RK3506 上板笔记：精简 Buildroot 和 32 位工具链"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "rk3506-linux-buildroot-notes"
weight: 78
description: "以 Luckfox Lyra 的官方文档为例，梳理 Buildroot、启动介质、板型和交叉编译。"
summary: "以 Luckfox Lyra 的官方文档为例，梳理 Buildroot、启动介质、板型和交叉编译。"
categories: ["Linux","MCU","嵌入式系统"]
tags: ["RK3506","Buildroot","ARMv7","Cortex-M0"]
toc: true
---

## 两颗架构要在记录里分开写

RK3506 的 Linux 侧使用三核 32 位 Cortex-A7。芯片还有 Cortex-M0，实时固件应使用其板商工程和对应裸机工具链，ARM Linux 的 `arm-linux-...` 工具链编出来的应用不能拿去给 M0 启动。不同板商是否交付 M0 示例、Linux 的 libc/浮点 ABI，均以自己板的 SDK 为准。[米尔 RK3506 资料](https://www.myir.cn/product/som/rk3506.html)

## Luckfox Lyra：先选板型和启动介质

Luckfox Lyra 的 SDK 文档以 Ubuntu 22.04 x86_64 为主机环境，给出 Buildroot 固件流程。下面这组命令只适用于对应 Lyra SDK，运行前先按文档解包和准备依赖：

```sh
./build.sh lunch
./build.sh
```

`lunch` 中按 Lyra / Lyra Plus、SDMMC / SPI NAND 等实际板型与介质选择。第一次整编确认产物和串口启动正常。此文档列的部件编译是 `./build.sh uboot`、`./build.sh kernel`、`./build.sh rootfs`，打包为 `./build.sh firmware`。这些名字来自 Lyra SDK，换板商先看它的清单，不要照搬。[Luckfox Lyra SDK 镜像编译](https://wiki.luckfox.com/Luckfox-Lyra/SDK-Image-Compilation/)

## 加一个用户态工具，先验证再集成

原镜像跑通后，想加 `ethtool` 时从相同板型配置进入 Buildroot 的配置界面（Lyra 文档为 `./build.sh buildroot-config`），启用包，按 SDK 规则保存配置，再构建 rootfs 并打包对应镜像。启动后跑 `command -v ethtool` 和 `ethtool eth0`，后面的接口名以 `ip -br link` 为准。确认包进了 rootfs，还要看驱动对读取链路参数的支持。[Luckfox Buildroot 配置](https://wiki.luckfox.com/Luckfox-Lyra/Buildroot-Configuration/)

应用侧从 SDK 查编译器前缀与 sysroot，按 [工具链笔记](../embedded-cross-toolchain-abi/) 检查一个动态 ELF，再用 `./hello` 验证。板上 `uname -m` 常显示 `armv7l`；是否 hard-float 要看 SDK 和程序 ELF，单看这个输出不能确认。项目要用 CAN、RS-485 或显示接口时，再拿载板原理图、引脚复用和设备树确认，先保留出厂配置验证结果。

[回到系统方案选型总览](../embedded-linux-build-overview/)
