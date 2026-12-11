---
title: "MCU 芯片规格与选型"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "mcu-chip-selection"
weight: 5
description: "对比不同 MCU 的控制外设、通信与内存，按实际采样和实时任务核对型号。"
summary: "对比不同 MCU 的控制外设、通信与内存，按实际采样和实时任务核对型号。"
tags: ["MCU","芯片选型","CoreMark"]
categories: ["嵌入式系统","MCU"]
toc: true
---

[原厂资料与校订](../embedded-glossary-and-references/)

## 1. 内核、存储与通信

STM32F1 与 STM32G4 分别用 **STM32F103C8** 和 **STM32G474RE** 举例。先按系列筛选，再按具体封装、Flash、SRAM、引脚复用和模块后缀下单。

| 项目 | HPM6E80 | ESP32-C3 | ESP32-C6 | ESP32-S3 | STM32F103C8 | STM32G474RE |
|---|---|---|---|---|---|---|
| 内核 | 双 32 位 RISC-V，各最高 600 MHz | 单 RISC-V，最高 160 MHz | HP RISC-V 最高 160 MHz + LP RISC-V 最高 20 MHz | 双 Xtensa LX7，最高 240 MHz | Cortex-M3，最高 72 MHz | Cortex-M4，最高 170 MHz |
| FPU/DSP | 双精度 FPU、DSP 扩展 | 无硬件 FPU | 无硬件 FPU；LP 核不等同于第二个 HP 核 | 单精度 FPU、SIMD 指令 | 无硬件 FPU | 单精度 FPU、DSP 指令；CORDIC、FMAC 外设 |
| 片内存储/扩展 | 2080 KB 片上 SRAM；HPM6E80 无片上 Flash；支持外接串行 Flash、PSRAM 和 SDRAM/SRAM | 400 KB SRAM；Flash 依料号；不按 PSRAM 方案选 | 512 KB HP SRAM + 16 KB LP SRAM；Flash 依料号；不按 PSRAM 方案选 | 512 KB SRAM；支持 PSRAM，Quad/Octal 与容量看芯片/模组料号 | 64 KB Flash、20 KB SRAM | 512 KB Flash、128 KB SRAM（含 32 KB CCM）；FSMC 静态存储接口只在部分较大封装提供 |
| 片上无线 | 无 | 2.4 GHz Wi-Fi 4 + BLE 5 | 2.4 GHz Wi-Fi 6 + BLE 5 + IEEE 802.15.4（Thread/Zigbee）；Matter 是应用层协议 | 2.4 GHz Wi-Fi 4 + BLE 5 | 无 | 无 |
| 有线以太网 | 千兆 MAC、3+1 端口 TSN 交换机、EtherCAT 从站控制器；HPM6E80 按外置 PHY 设计，勿套用其他型号的内置 PHY 规格 | 无片上以太网 MAC | 无片上以太网 MAC | 无片上以太网 MAC | 无片上以太网 MAC | 无片上以太网 MAC |
| CAN | 8× CAN FD | 1× TWAI（经典 CAN） | 2× TWAI（经典 CAN，不兼容 FD 帧） | 1× TWAI（经典 CAN） | 1× bxCAN（经典 CAN） | 3× FDCAN，核对引脚是否能同时使用 |

## 2. 控制外设与典型用途

| 芯片 | PWM 与模拟资源 | 适合先做什么原型 |
|---|---|---|
| HPM6E80 | 100 ps 级高分辨率 PWM、专用运动闭环模块、4× 16 位 ADC、8× 比较器；比较器内置 8 位 DAC，可作比较阈值，不当作通用输出 DAC | 多轴伺服、带 EtherCAT 从站的驱动或运动 IO；先测同步、ADC 触发与硬件关断 |
| ESP32-C3 | LEDC、SAR ADC；偏联网与传感 | Wi-Fi 传感节点；先测发射电流峰值、重连时间和整板休眠电流 |
| ESP32-C6 | LEDC、MCPWM、SAR ADC | Thread/Zigbee/Matter 节点；先确定目标协议栈与产品认证要求，再测配网、休眠和重连 |
| ESP32-S3 | LEDC、MCPWM、SAR ADC；有 LCD/DVP 接口 | 小屏、摄像头、轻量推理；测帧缓冲峰值、PSRAM 带宽与 Wi-Fi 并发 |
| STM32F103C8 | 通用/高级定时器、2× 12 位 ADC；高级定时器支持互补 PWM | 基础 IO、串口、简单 IO 从站；先查 Flash/SRAM 余量和封装复用 |
| STM32G474RE | HRTIM 标称分辨率 184 ps，5× 12 位 ADC、6× 运放、7× 比较器、7× DAC 通道（部分内部） | FOC、电源数字控制、快速采样；先测 ADC 触发、采样噪声与关断链路 |

100 ps/184 ps 是 PWM 边沿调节分辨率，不是控制周期，也不等同于板上所有输出的精度、抖动或最小脉宽。CAN 控制器不含板级总线收发器；外置器件、电源、隔离与终端须单独核对。

## 3. CoreMark 只作背景信息

| 芯片／来源口径 | 厂商标称 CoreMark | 比较时注意 |
|---|---:|---|
| HPM6E00 系列产品页 | >6780 | 厂商系列宣传值，不按单核或具体固件验收 |
| ESP32-C3，数据手册 Features | 483.27 | 单核 160 MHz |
| ESP32-C6，数据手册 Features | 496.66 | HP 核 160 MHz，不把 LP 核算入 |
| ESP32-S3，数据手册 Features | 1329.92 | 双核 240 MHz，不能当作单线程成绩 |
| STM32F103C8 | 原笔记为 177 | 未由所列数据手册确认测试条件，不用于横向排名 |
| STM32G4，ST 系列页 | 569 | ST 系列页口径，不与原笔记的 550 直接混用 |

做任务基准时记录 `固件提交、编译器/优化级别、运行核数、内存位置、缓存状态和系统负载`；FOC、数字滤波或网关传输用各自的最坏延迟、可服务通道数及内存余量判定，不以 CoreMark 单点排名代替。

## 延伸阅读

[DSP 与 MCU 外设能力总表](../dsp-mcu-peripheral-comparison/)按外设和引脚展开对比。

---

本文整理自《嵌入式 Linux 与 MCU 知识体系》专题笔记。返回[嵌入式 Linux 与 MCU 知识体系](../embedded-linux-mcu-knowledge-map/)。
