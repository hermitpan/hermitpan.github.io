---
title: "T153 上板笔记：ARM Linux 和 E907 固件分开构建"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "t153-linux-amp-notes"
weight: 80
description: "以 T153 Linux BSP 为例，走一遍 ARM32 用户态和 RISC-V E907 实时固件的验证。"
summary: "以 T153 Linux BSP 为例，走一遍 ARM32 用户态和 RISC-V E907 实时固件的验证。"
categories: ["Linux","MCU","嵌入式系统"]
tags: ["T153","ARMv7","E907","AMP"]
toc: true
---

## T153：第一版跑 Linux，实时固件先留原样

以米尔 MYD-YT153MX 为例，T153 用 Cortex-A7 主核跑 32 位 ARM Linux，另有玄铁 E907 RISC-V 实时协处理器。该板商对不同存储与显示配置列出了不同镜像，还有带 RT 补丁的 Buildroot 镜像。先对照板上的 eMMC 或 NAND、连接屏幕及板型版本拿厂商镜像，别把 T527 的 AArch64 产物换名字打包进来。[米尔 T153 板卡与软件清单](https://www.myir.cn/product/som/t153/myc-yt153mx.html)

第一轮只做板级验收：串口出日志、存储挂载、网口连通。读 `uname -m`、`uname -r`、`/etc/os-release`，读 `/proc/device-tree/model`。软件能动后再单测 CAN 或其他项目外设。下面只读检查接口，由板商镜像提供对应工具时可用：

```sh
ip -br link
ip -details -statistics link show can0
cat /proc/interrupts
```

若 `can0` 不存在，先确认接口名、DTB、驱动和载板收发器。物理总线收发请接自己的隔离台架，按实际终端电阻和速率测试。关于 SocketCAN 的软件用法见 [can-utils 笔记](../can-utils-socketcan/)。

## ARM Linux 和 E907 输出不能串线

| 侧别 | 产物 | 第一项确认 |
| --- | --- | --- |
| Cortex-A7 | ARM32 Linux 程序、Linux 内核或 rootfs | SDK 前缀、libc、ARM 浮点 ABI 和 ELF，先跑 `hello` |
| E907 | 由板商实时核 SDK 生成的固件 | 编译器目标、ISA 和 ABI、链接脚本、共享内存与镜像加载约定 |

E907 不是另一套 ARM Linux 用户态。厂商文档没声明 `remoteproc` 或 OpenAMP 时，不预设它的启动方法。用同版 BSP 的实时示例确认固件启动，再做 echo/递增计数的通信实验。Linux 端记录序号、往返时间与超时，实时端记录任务周期或将输出脉冲交给仪器。步骤见 [双核最小联调笔记](../linux-mcu-amp-toolchains/)。

## PREEMPT_RT 和 E907 方案怎么试

目标只是 Linux 后台服务偶发超时，先从厂商 RT 镜像入手，在真实磁盘/网口负载下量尾延迟。要求外设输入到输出都有明确时限时，按项目需求考虑由实时核独立完成关键路径，Linux 负责上层服务。两种方案都用相同台架和测点量，不把 Linux 的 [cyclictest](../cyclictest-periodic-latency/) 输出当作外部响应时间。GPIO 边沿如何作尺子，见 [周期抖动实测笔记](../periodic-jitter-measurement/)。

[回到系统方案选型总览](../embedded-linux-build-overview/)
