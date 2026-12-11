---
title: "Linux + 实时核：两套工具链和一次最小联调"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "linux-mcu-amp-toolchains"
weight: 81
description: "了解 Linux 主核和 MCU/RISC-V 实时核的构建、装载与通信边界。"
summary: "了解 Linux 主核和 MCU/RISC-V 实时核的构建、装载与通信边界。"
categories: ["Linux","MCU","嵌入式系统"]
tags: ["AMP","MCU","RISC-V","远程处理器"]
toc: true
---

## 这块板到底哪颗核在跑什么

以 RK3506（A7 + M0）和 T153（A7 + E907）为例，Linux 主核跑服务和文件系统，另一颗核可以跑裸机或 RTOS。AMP 的具体分工由板商固件、启动代码和 BSP 决定。ARM Linux 应用一般是 Linux ABI 的 ELF。Cortex-M 固件可能是裸机 ELF 或厂商打包的二进制。RISC-V 固件有自己的编译器、ISA/ABI 和装载地址。分别保存编译器版本、链接脚本、map 文件和固件校验值。[Linux remoteproc 框架](https://docs.kernel.org/staging/remoteproc.html)

## 先证实有通道，再跑消息

板商示例可能通过 remoteproc/rpmsg，也可能走自定义加载与通信。先按 SDK 启动方式确认实时核日志或板载状态。若板上 Linux 暴露 remoteproc，可以先只读查看名字、状态和配置的固件名：

```sh
for processor in /sys/class/remoteproc/remoteproc*; do
    [ -d "$processor" ] || continue
    printf '\n%s\n' "$processor"
    cat "$processor/name" "$processor/state" "$processor/firmware"
done
ls /sys/bus/rpmsg/devices 2>/dev/null
```

共享内存范围、缓存一致性、地址映射和 mailbox 中断需要 Linux 设备树与实时核工程约定一致。设备或控制器由谁使用也要先定好，避免 Linux 驱动和实时侧同时配置。新固件首次验证用专用测试板，不接正在被控制的外设或负载。[Linux rpmsg 框架](https://docs.kernel.org/staging/rpmsg.html)

## 最小联调我只发序号和一小段数据

1. 先跑板商已知能用的 echo 示例。从 Linux 发协议版本、序号和固定长度 payload，另一侧返回同一序号和处理结果。逐条对 payload 和长度。
2. 记录 1,000 条请求的响应、超时、重复、乱序和 P99。往返时间统一用同一侧的单调时钟测，再加后台负载跑同样一轮。若有格式不符或漏回应，先查通道绑定、版本、缓冲区长度和复位前后的消息状态。
3. Linux 或实时核独立重启后再发一次。序号可能从头开始，增加会话编号或重新握手能帮助分清旧响应和新请求。保留双方版本、日志和压测配置。

这组数据只能代表通信链路。需要验证 E907/M0 的输入到输出响应时，在实时侧打 GPIO 标记，用同一仪器的两路通道测，按 [周期抖动实测笔记](../periodic-jitter-measurement/) 记录周期、最大响应时间和超限次数。

[回到系统方案选型总览](../embedded-linux-build-overview/)
