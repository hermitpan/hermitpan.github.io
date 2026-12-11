---
title: "T527 上板笔记：Ubuntu 与厂商 Tina BSP 怎么选"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "t527-linux-bsp-notes"
weight: 79
description: "区分 T527 的 AArch64 Linux、目标 BSP 与异构核，并记录视频、网口等验证步骤。"
summary: "区分 T527 的 AArch64 Linux、目标 BSP 与异构核，并记录视频、网口等验证步骤。"
categories: ["Linux","嵌入式系统"]
tags: ["T527","Tina Linux","AArch64","BSP"]
toc: true
---

## 先拿板卡资料确认三个名字

T527 的 Linux 主核用 Cortex-A55。米尔 MYC-LT527 资料同时列出 Cortex-A55、HiFi4 DSP、RISC-V 实时核和不同 variant 的硬件配置，区分 Ubuntu、Tina 和 Android 的接口支持。也有 Radxa Cubie A5E 文档同时覆盖 A527 和 T527，下载镜像前要确认手上实际是哪一个 variant。记清 SoC、核心板和载板这三项，才能决定用哪份镜像。项目需要 NPU 时核对具体芯片型号和板商支持矩阵，不按同系列统算。[米尔 MYC-LT527](https://www.myir.cn/product/som/t527/myc-lt527.html) · [Radxa Cubie A5E](https://docs.radxa.com/en/cubie/a5e)

## Ubuntu 还是 Tina，看准备验什么

若先跑 Python、网络服务和常用 Linux 工具，选板商提供且验证过外设的 Ubuntu/Debian 类镜像，便于装包和排障。Tina 是全志的嵌入式 Linux SDK/系统方案；做厂商驱动、细粒度裁剪或镜像集成时，可以按板卡发布的 Tina 分支和 BSP 手册走。Tina、Ubuntu 的生成方式和 SDK 命令不必一致，不能在陌生 SDK 目录直接套其他板的脚本。以板商发布清单为准。[全志开发者文档中心](https://developers.allwinnertech.com/docs)

我会用可恢复的测试板或介质，对每份候选镜像做相同项目：

```sh
uname -m
uname -r
cat /etc/os-release
tr '\0' '\n' < /proc/device-tree/model
ip -br link
ls -l /dev/dri /dev/video* /dev/media* 2>/dev/null
```

网络除了识别网口还要按用途记录速率、收发和错误计数。摄像头/显示拿同一模块或面板、同一模式跑厂商示例，保存驱动日志与实测帧率。某个 rootfs 能启动只够说明启动链基本通，没出现的设备节点还得对照驱动绑定、供电和 DTB。把镜像版本、内核版本和应用产物一起归档，别只记“Ubuntu 比 Tina 好用”。

## 主核编应用，实时核或 DSP 另开工程

T527 的 A55 用户态一般从 AArch64 SDK 起步。板端先跑 [最小 ELF 验证](../embedded-cross-toolchain-abi/)，再为部署镜像接入 CMake 与 sysroot。RISC-V 和 DSP 选各自的官方工程、编译器、固件打包和加载方式。若 Linux 侧没交付对应的通信端点，先验 Linux 外设和业务，不假定另一核能用通用工具随时启动。

[回到系统方案选型总览](../embedded-linux-build-overview/)
