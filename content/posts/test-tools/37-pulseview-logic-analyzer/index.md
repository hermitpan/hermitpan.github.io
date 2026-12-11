---
title: "PulseView：看引脚边沿，解码 UART、I²C 和 SPI"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "pulseview-logic-analyzer"
weight: 66
description: "用逻辑分析仪核对引脚时序、协议数据和板级周期。"
summary: "用逻辑分析仪核对引脚时序、协议数据和板级周期。"
tags: ["逻辑分析仪","I²C","SPI","UART"]
categories: ["MCU","通信","嵌入式系统"]
toc: true
---

## 先看波形，再挂解码器

刚换板子或驱动时，我会先上逻辑分析仪确认引脚有没有活动。PulseView 适合低压数字信号。电平质量、过冲和上升时间还是交给示波器。接探头前核对仪器允许的输入电压，板和分析仪共地。用短地线，先保存引脚对应关系。

以 I²C 为例，CH0 接 SCL，CH1 接 SDA。设置 10 MS/s，选 50 ms 窗口，先开始采样再发一次已知寄存器读取。采样率要覆盖实际最快边沿和窄脉冲，10 MS/s 只是这个低速案例的起点。挂 I²C decoder 并映射两根线，跟着 Start、地址、ACK、寄存器、Repeated Start、读数据、Stop 顺序检查。UART 要单独核对波特率、位数、校验和停止位，SPI 要先看 CS 有效电平和 SCK 空闲电平，再设 CPOL/CPHA。[sigrok PulseView 项目](https://sigrok.org/wiki/PulseView)

## 总线为什么读不到数据

读数演示：SCL 两个相邻上升沿差 2.50 μs，约 400 kHz。解码器显示 7 位地址 `0x48`，第一个地址字节后 SDA 为高，后面没有寄存器交易。这时先核对地址来源、引脚复用和器件供电。读事务的最后一个数据字节后主机给 NACK 属于常见收尾，不能和地址没人应答混在一起。

留原始会话和截图，记录采样率、信号电平、触发点、总线模式和解码参数。测一个 ISR 响应时间时，改接外设输入和标记输出，使用同次采集的两个通道相减。见 [周期抖动笔记](../periodic-jitter-measurement/)。

[返回测试工具选型总览](../test-tools-overview/)
