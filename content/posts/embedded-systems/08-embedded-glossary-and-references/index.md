---
title: "嵌入式术语、校订与参考资料"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "embedded-glossary-and-references"
weight: 9
description: "整理常用术语、易混规格和原厂资料，核对 SoC、MCU、板卡与系统软件的边界。"
summary: "整理常用术语、易混规格和原厂资料，核对 SoC、MCU、板卡与系统软件的边界。"
tags: ["术语","数据手册","BSP"]
categories: ["嵌入式系统","Linux","MCU"]
toc: true
---

## 1. 常用术语

| 术语 | 工程中如何理解 |
|---|---|
| SoC／SoM／底板 | SoC 是芯片；SoM 是含芯片、内存和存储等的核心板；底板提供连接器、供电、PHY 和收发器等实体接口 |
| BSP／DTB | BSP 是板级软件支持包；DTB 是编译后的设备树，描述该板的硬件连接与资源，不会替代驱动 |
| AMP／RPMsg | AMP 将不同任务分配给可运行不同软件的核心；RPMsg 是可用的核间消息框架之一，依赖双方固件及资源配置 |
| GPU／VPU／NPU／ISP | 分别负责图形、视频编解码、神经网络推理和图像信号处理；ISP 能处理摄像头图像，不代表有通用 VPU |
| TOPS／CoreMark | TOPS 是指定运算口径下的算力，CoreMark 是 CPU 基准；采购不能用两者替代应用基准 |
| GMAC／PHY／PTP | GMAC 是千兆 MAC，PHY 负责物理信号，PTP 是时间同步协议；硬件时间戳还需驱动和系统配置 |
| TWAI／bxCAN／FDCAN | 控制器或外设名称；本资料中的 ESP32 TWAI、STM32F103 bxCAN 为经典 CAN，STM32 FDCAN 同时支持经典和 FD 模式 |
| ADC／PWM／FOC | ADC 将模拟量数字化；PWM 调节输出脉冲；FOC 是磁场定向控制方法，要求采样、计算和输出时序配合 |

## 2. 原始对比表校订

| 原笔记表述 | 写入时采用的口径 |
|---|---|
| RK3588 无原生 CAN | 芯片有 CAN 控制器，Linux 有 `rockchip,rk3588-canfd` 驱动匹配；采购时仍需核对 BSP、引脚、收发器以及实际 FD 收发 |
| RK3588 的 AV1/H.265 都能 8K@60 | 不能将产品页「最高 8K@60」套到全部编码。按编码、profile、分辨率和帧率拆开列，并用目标流验证 |
| T153 视频能力弱，RK3506 可软解 720p | T153MX-BCX 的 ISP 用于采集处理，FET153-S 和 FET3506J-S 板商规格均不列通用 VPU；720p 不作为 RK3506 的固定软解指标 |
| T527/T153/RK3506/STM32MP157 的 GB 值可直接用于选板 | SoC 地址口径与板商 RAM 配置分列。例如 T153MX-BCX 标称可达 4 GB，FET153-S 提供的配置最高 1 GB |
| HPM6E80X 无 PSRAM、只有 ADC | `HPM6E80X` 不作为完整订货号。HPM6E80 支持外部串行 PSRAM 和 SDRAM，系列数据手册还列比较器及其内部 8 位 DAC |
| ESP32-C3/C6/S3 约 140／280／1400 CoreMark | 采用乐鑫各数据手册 Features 页的 483.27／496.66／1329.92；前两项是 160 MHz 单主核，S3 为 240 MHz 双核结果 |
| STM32F1/G4 全系列都按同一组外设与 CoreMark 对比 | 分别用 STM32F103C8、STM32G474RE 作型号示例；G4 的 HRTIM、运放、DAC 数量不推广到所有 SKU |

## 3. 原厂与板卡资料入口

| 对象 | 入口 | 核对内容 |
|---|---|---|
| T527 | [飞凌 FET527N-C](https://www.forlinx.com/product/t527-175.html) · [FET527N-UP4](https://www.forlinx.com/product/T527n-227.html) | CPU 档位、硬编解码、内存配置和底板接口复用 |
| T153 | [全志 T153MX-BCX](https://www.allwinnertech.com/index.php?a=index&c=product&id=145&solveid=37) · [飞凌 FET153-S](https://www.forlinx.net/product/t153-s-system-on-module-171.html) | 芯片与板卡 RAM、协核、GMAC、CAN FD、LocalBus 和 ISP |
| RK3588 | [瑞芯微 RK3588 规格简表](https://www.rock-chips.com/uploads/pdf/2022.8.26/191/Rockchip%20RK3588%20Brief%20Datasheet%20V1.0_20250828.pdf) · [友善 NanoPC-T6](https://wiki.friendlyelec.com/wiki/index.php/NanoPC-T6) · [飞凌 RK3588 系列板卡](https://www.forlinx.net/product-list-192.html) · [Linux CAN 驱动](https://github.com/torvalds/linux/blob/master/drivers/net/can/rockchip/rockchip_canfd-core.c) | 处理器、分编码媒体指标、物理端口和特定内核的 CAN 支持 |
| RK3506 | [瑞芯微 RK3506](https://www.rock-chips.com/a/en/products/RK35_Series/2025/1208/2126.html) · [飞凌 FET3506J-S/B-S](https://www.forlinx.net/product/rk3506j-s-system-on-module-162.html) | J/B 子型号、板卡 DDR、CAN FD、DSMC 和 FlexBus 复用 |
| STM32MP157 | [ST STM32MP157C 数据手册](https://www.st.com/resource/en/datasheet/stm32mp157c.pdf) · [STM32MP157F 数据手册](https://www.st.com/resource/en/datasheet/stm32mp157f.pdf) | 主频档位、FDCAN、图形和协核资源 |
| HPM6E80 | [先楫 HPM6E00 产品页](https://www.hpmicro.com/product-center/microcontroller/hpm6e00) · [选型表](https://www.hpmicro.com/product-center/microcontroller/hpm6e00/6e00-selection-table) · [HPM6E00 数据手册](https://www.hpmicro.com/Public/Uploads/uploadfile/files/20250414/HPM6E00DSV010.pdf) | 完整料号、以太网 PHY 配置、存储接口、高精度 PWM 和模拟资源 |
| ESP32 | [C3 数据手册](https://documentation.espressif.com/esp32-c3_datasheet_en.pdf) · [C6 数据手册](https://documentation.espressif.com/esp32-c6_datasheet_en.pdf) · [S3 数据手册](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf) | 模组资源、TWAI、FPU/SIMD、PSRAM、CoreMark 测试口径 |
| STM32F1/G4 | [STM32F103C8 数据手册](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf) · [STM32G474RE 数据手册](https://www.st.com/resource/en/datasheet/stm32g474re.pdf) · [ST STM32G4 系列](https://www.st.com/en/microcontrollers-microprocessors/stm32g4-series.html) | 订货型号、模拟与定时器资源、CAN 版本、CoreMark 口径 |
| Linux 与 EtherCAT | [设备树用法](https://docs.kernel.org/devicetree/usage-model.html) · [remoteproc](https://docs.kernel.org/staging/remoteproc.html) · [RPMsg](https://docs.kernel.org/staging/rpmsg.html) · [SocketCAN](https://docs.kernel.org/networking/can.html) · [EtherCAT 技术说明](https://www.ethercat.org/en/technology.html) | 驱动框架、核间交互和工业总线观测项 |

引用板商规格只说明所列板卡配置，不代表其他底板或批次可用。资料未按具体子型号给出明确数值时，用「未确认」或「待实测」保留边界，不据此认定功能存在或缺失。

## 延伸阅读

[Linux 主板规格与选型](../embedded-linux-board-selection/)和[MCU 芯片规格与选型](../mcu-chip-selection/)给出器件能力的核对示例。

---

本文整理自《嵌入式 Linux 与 MCU 知识体系》专题笔记。返回[嵌入式 Linux 与 MCU 知识体系](../embedded-linux-mcu-knowledge-map/)。
