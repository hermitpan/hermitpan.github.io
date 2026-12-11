---
title: "嵌入式 Linux 方案选型：拿到一块板，先装什么"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "embedded-linux-build-overview"
weight: 70
description: "拿 RK3588、RK3506、T527、T153 对照 Ubuntu、Buildroot、Yocto、厂商 BSP 与交叉编译。"
summary: "拿 RK3588、RK3506、T527、T153 对照 Ubuntu、Buildroot、Yocto、厂商 BSP 与交叉编译。"
categories: ["Linux","嵌入式系统"]
tags: ["嵌入式 Linux","BSP","系统选型"]
toc: true
---

在 PC 上装 Ubuntu、给板子刷 Ubuntu、用 Buildroot 做固件，是三件事。刚接到板子时，我先找准确的板型和能启动的厂商镜像，再决定要不要自己构建。只知道 SoC 名称，通常还不够选设备树和启动镜像。

## 系统方案怎么选

| 方案 | 适合先做什么 | 接手后还要维护什么 |
| --- | --- | --- |
| Ubuntu / Debian 板卡镜像 | 快速启动服务、装调试工具、试 Qt 或 Python | 厂商内核与用户态软件包的配合，更新和回滚 |
| Buildroot | 给设备做固定软件清单和可整包重建的 rootfs | 固定配置、软件包版本、镜像更新机制和数据分区策略 |
| Yocto / OpenEmbedded | 多板型、多产品共用一套软件与 BSP，导出产品级 SDK | layer 版本、recipe、缓存与持续集成 |
| 厂商 BSP（含 Tina 等） | 先把板上的显示、摄像头、NPU、网口、启动介质跑通 | 板级补丁、配套的固件和运行库、厂商分支更新 |
| OpenWrt / Android | 前者适合路由和网关，后者适合 Android 应用与触控终端 | 对应板型的端口支持、升级流程和专用构建链 |

[Ubuntu / Debian 笔记](../ubuntu-debian-embedded-linux/)、[Buildroot 笔记](../buildroot-bsp-workflow/)、[Yocto 笔记](../yocto-bsp-workflow/)分别给了落地步骤。厂商 BSP 和前三种方案可以叠加：例如 U-Boot、内核、设备树都取自 BSP，用户态用 Buildroot 生成。平台没提供板卡支持时，先把移植工作量算进去。

## 四款芯片先认主核，再认板型

| SoC | 常见 Linux 主核与架构 | 实际下手的方向 |
| --- | --- | --- |
| [RK3588](../rk3588-linux-bsp-notes/) | Cortex-A76 / A55，AArch64 | 先用对应板卡的 Debian/Ubuntu 或厂商镜像，单独验 GPU、视频编解码与 NPU |
| [RK3506](../rk3506-linux-buildroot-notes/) | Cortex-A7，32 位 ARM | 优先跟随已有 BSP。以 Luckfox Lyra 为例可从 Buildroot 起步，Cortex-M0 另编固件 |
| [T527](../t527-linux-bsp-notes/) | Cortex-A55，AArch64 | 用板商明确支持的 Ubuntu/Debian 或 Tina 等镜像，按板型验证媒体和异构组件 |
| [T153](../t153-linux-amp-notes/) | Cortex-A7，32 位 ARM | 可从板商 Buildroot 镜像验证 Linux；E907 是单独构建的 RISC-V 实时侧 |

表中的架构是选编译器的第一步，板上动态库还要匹配 libc、浮点 ABI、加载器和厂商 SDK。板型、载板版本和启动介质不同也会影响镜像。各板卡笔记列出了对应的厂商资料。

## 我会先保留一份能回去的基线

1. 记下核心板、载板版本、启动介质、SDK 发布版本，再保留原镜像和串口参数。
2. 用厂商镜像启动。先看串口、存储、网络，再验项目真正要用的外设。得到基线后再动配置。
3. 抄下 `uname -m`、`uname -r`、`/etc/os-release`，把板上的一个动态可执行文件拿到开发机，用 `readelf` 看位数和解释器。照 [工具链笔记](../embedded-cross-toolchain-abi/) 编一个最小程序到板上运行。
4. 简单程序能跑，再接项目编译和部署。用 [CMake 笔记](../cmake-cross-build-arm/) 接入依赖；做系统镜像或驱动时看 [BSP 启动链笔记](../embedded-linux-bsp-boot-dtb/)；需要第二颗核运行固件时看 [AMP 双工具链笔记](../linux-mcu-amp-toolchains/)。

上板命令和案例输出用于复现和核对，本文没有把厂商支持清单或预期输出当成本次上板实测。
