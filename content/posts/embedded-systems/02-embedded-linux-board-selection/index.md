---
title: "Linux 主板规格与选型"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "embedded-linux-board-selection"
weight: 3
description: "按计算、内存、显示、网络和 BSP 能力选 Linux 主板，区分芯片规格、载板接口和实测结果。"
summary: "按计算、内存、显示、网络和 BSP 能力选 Linux 主板，区分芯片规格、载板接口和实测结果。"
tags: ["嵌入式 Linux","主板选型","BSP"]
categories: ["嵌入式系统","Linux"]
toc: true
---

[原厂资料与校订](../embedded-glossary-and-references/)

## 1. 处理器、图形与视频

| 项目 | T527（全志） | T153（全志） | RK3588（瑞芯微） | RK3506（瑞芯微） | STM32MP157（ST） |
|---|---|---|---|---|---|
| Linux 应用 CPU | 8× Cortex-A55，64 位；FET527N-C 为 4×1.8 + 4×1.4 GHz | 4× Cortex-A7，32 位，最高 1.6 GHz | 4× Cortex-A76 + 4× Cortex-A55，64 位 | 3× Cortex-A7，32 位；J 最高 1.5 GHz，B 最高 1.6 GHz | 2× Cortex-A7，32 位；A/C 最高 650 MHz，D/F 最高 800 MHz，受温度等级约束 |
| 片内协核 | 玄铁 E906，最高 200 MHz；另有 HiFi4 DSP | 玄铁 E907，最高 600 MHz | 3× Cortex-M0，用于片内子系统；不要默认可加载用户实时固件 | Cortex-M0；原笔记为 200 MHz，实际时钟须核对 BSP | Cortex-M4，最高 209 MHz，带单精度 FPU |
| 制程 | 原笔记为 22 nm，未据所列公开资料确认 | 原笔记为 22 nm，未据所列公开资料确认 | 8 nm | 22 nm | 原笔记为 28 nm，未据所列公开资料确认 |
| 图形 | Mali-G57；T527N 规格为 MC1 | G2D 2D 加速，不按 3D GPU 选型 | Mali-G610 MC4，另有 2D 引擎 | 2D 图形引擎 | 3D GPU，支持 OpenGL ES 2.0 |
| NPU | 2 TOPS（INT8，核对 T527 子型号） | T153MX-BCX 公开规格未列；FET153-S 标为无 | 6 TOPS（INT8） | 无 | 无 |
| 视频与采集 | H.265 最高 4K@60 解码；H.264 最高 4K@30 解码、4K@25 编码；另有 CSI | 集成 CSI、ISP；FET153-S 规格不含通用 VPU | H.265/VP9 最高 8K@60 解码，H.264 最高 8K@30 解码，AV1 最高 4K@60 解码；H.264/H.265 最高 8K@30 编码 | 无通用 VPU；软解能力以编码、码率、分辨率和负载实测 | 有摄像头接口与显示控制器；资料未列通用硬件视频编解码器 |

## 2. 内存、网络与扩展

| 项目 | T527 | T153 | RK3588 | RK3506 | STM32MP157 |
|---|---|---|---|---|---|
| DDR 容量口径 | FET527N-C 配 1／2／4 GB LPDDR4 | T153MX-BCX 芯片最高 4 GB；FET153-S 配 256 MB／512 MB／1 GB | 有 32 GB 板卡配置；不是所有 RK3588 主板都配 32 GB | FET3506J-S/B-S 配 256／512 MB DDR3；不把原笔记 1 GB 当板卡配置 | 芯片外接 DDR 最高 1 GB；板卡容量另查 |
| 以太网 | 2× GMAC；实际百兆/千兆由 PHY、复用和底板决定 | T153MX-BCX 规格为 3× 千兆 GMAC，底板未必全引出 | 2× 千兆以太网控制器；板端口以实际设计为准 | FET3506J-S 提供 2× 百兆 RMII | 1× 千兆 Ethernet MAC，支持 IEEE 1588 时间戳 |
| CAN | 2× CAN；OK527N-UP4 标为经典 CAN 2.0B | T153MX-BCX：2× CAN FD | 有原生 CAN；针对具体芯片修订版、BSP 和板卡复核 FD | FET3506J-S：2× CAN FD，兼容经典 CAN | 2× FDCAN，支持 TTCAN 功能 |
| 扩展总线 | PCIe 2.1／USB 3.x 复用资源；另有 USB 2.0 | LocalBus 可对接 FPGA；USB 2.0 以板卡为准 | PCIe 3.0（最高 ×4）、SATA 3、USB 3.1 Gen 1；部分 PHY 复用，不等同于 RK3588S/S2 | DSMC/FlexBus、USB 2.0、MIPI DSI/RGB | Quad-SPI、FMC、DFSDM、USB 2.0、RGB/MIPI DSI |
| 软件入口 | 全志/板商 Linux BSP；验证显示、视频和 NPU 工具链 | Tina Linux + RTOS/裸机 AMP；可评估 PLC 和 EtherCAT 主站 | 板商 Linux/Android；验证 RKNN、MPP 和目标内核支持 | 板商 Linux BSP；如需 M0 固件，先核对 SDK | OpenSTLinux + STM32CubeMP1；主线支持进度逐外设核对 |

GMAC 是片上 MAC，RGMII/RMII 是 MAC 到 PHY 的接口。板卡规格应另写「可同时使用的端口数、PHY 型号、隔离、速率和复用条件」。4 GB 地址上限也不等于应用可用 4 GB；要扣除系统、保留区和多媒体缓冲。

## 3. 按应用选择验证对象

| 应用 | 候选 | 首轮验证 |
|---|---|---|
| 低成本小屏 HMI、简单 IO | RK3506 | 目标屏实测刷新与触控延迟；同时跑网络、日志，记录内存峰值 |
| PLC、运动协调、EtherCAT 主站 | T153；如端口和时序要求较低也可评估其他平台 | 固定从站、PDO 和周期，在 HMI 与 IO 负载下记录调度抖动、WKC 和掉线恢复 |
| 工业 HMI、轻量视觉 | T527；ST 工具链及片内协核优先时评估 STM32MP157 | 在目标屏和摄像头上跑完整链路；核对 NPU 算子、内存以及片内协核资源归属 |
| 多路视觉、较重推理、高清视频 | RK3588 | 检查模型量化、回退算子、视频 profile 和 DMA 缓冲；并发下量测延迟与功耗 |
| HMI 加本地实时控制 | STM32MP157，或 Linux 主板加独立 MCU | 分别复位 Linux 与 MCU，检查输出行为、IPC 重连、启动耗时与硬件联锁 |

选型记录至少包含 `芯片订货号、核心板与底板版本、内存/存储、内核与 DTB、BSP 来源、可并用的接口、典型及最坏负载、实测结果`。不按制程或 TOPS 单项判定整机性能，也不将芯片的安全功能视为整机已通过认证。

## 延伸阅读

[Linux 启动与驱动移植](../linux-boot-and-driver-porting/)接着讨论启动日志、设备树和外设枚举。

---

本文整理自《嵌入式 Linux 与 MCU 知识体系》专题笔记。返回[嵌入式 Linux 与 MCU 知识体系](../embedded-linux-mcu-knowledge-map/)。
