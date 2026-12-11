---
title: "OpenOCD：通过 CMSIS-DAP 或 J-Link 看 MCU 执行现场"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "openocd-mcu-debugging"
weight: 67
description: "用 OpenOCD 和交叉 GDB 接入测试 MCU，查看断点、寄存器和栈。"
summary: "用 OpenOCD 和交叉 GDB 接入测试 MCU，查看断点、寄存器和栈。"
tags: ["OpenOCD","SWD","GDB","单片机"]
categories: ["MCU","通信","嵌入式系统"]
toc: true
---

## 调试器上电前先确认目标板

常见现场是程序卡在启动、外设初始化或异常处理。保存同一构建的 `firmware.elf` 和调试符号。SWD 通常需连接 SWDIO、SWCLK、GND 和调试器要求的目标参考电压。用本板的调试探针及目标配置。下面以 CMSIS-DAP 和 STM32F4 为例，仅在控制台所在机器监听：

```sh
openocd -c 'bindto 127.0.0.1' -f interface/cmsis-dap.cfg -f target/stm32f4x.cfg
```

另开终端运行 `arm-none-eabi-gdb firmware.elf`，连接已运行的固件。先暂停读状态。复位会改变现场，所以第一次检查先不用 reset。

```gdb
target extended-remote localhost:3333
monitor halt
info registers
bt
x/8i $pc
```

## 停在 HardFault 后记什么

演示记录：PC 为 `0x08001234`，SP 为 `0x20001fa0`，当前正停在 HardFault 处理函数。保存当前寄存器和反汇编后，再结合 MCU 架构查看异常时压入栈的寄存器（注意 MSP/PSP 和堆栈帧格式）。最后用 [addr2line](../addr2line-symbolized-backtraces/) 查异常前的 PC。若程序卡在初始化，可在可复现台架上恢复运行并下硬件断点 `hbreak main`，记录是否到达。实时性轮次不要单步或断点。[OpenOCD 的 GDB 接入文档](https://openocd.org/doc/html/GDB-and-OpenOCD.html)

[返回测试工具选型总览](../test-tools-overview/)
