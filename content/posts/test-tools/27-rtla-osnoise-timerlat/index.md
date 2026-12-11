---
title: "rtla：OSNOISE、timerlat 与中断时延"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "rtla-osnoise-timerlat"
weight: 56
description: "分别观测 CPU 非自愿噪声、timerlat 中断处理与线程唤醒阶段。"
summary: "分别观测 CPU 非自愿噪声、timerlat 中断处理与线程唤醒阶段。"
tags: ["rtla","中断时延","周期抖动","OSNOISE"]
categories: ["Linux","嵌入式系统"]
toc: true
---

## 同一块板先跑两轮

rtla 是内核实时分析工具集。`osnoise` 用于观察运行在某个 CPU 上的测量线程被中断了多久。`timerlat` 为周期定时器记录 IRQ 采样点和线程运行采样点到期望到期时刻的距离。先用 `rtla timerlat top --help` 和 `rtla osnoise top --help` 核对板上版本，下面选可用的 CPU 2，分别跑 30 秒。

```sh
sudo rtla osnoise top -c 2 -d 30s -q
sudo rtla timerlat top -c 2 -d 30s -q
sudo rtla timerlat hist -c 2 -d 30s
```

两个 tracer 分开跑。比如给采集线程增加后台网络流量，用相同的 CPU、优先级和测试周期复跑。`top` 先看每核和最大值，`hist` 保留延迟分布。换了加载方式或同时开了其他跟踪工具，给记录补上这项变动。[rtla timerlat top 手册](https://docs.kernel.org/tools/rtla/rtla-timerlat-top.html)

## 从内核文档抄下 CPU 2 这一行

内核文档展示的采集约 12 秒。CPU 2 有 12,322 次采样，IRQ 平均 1 μs、最大 12 μs，线程平均 9 μs、最大 23 μs。这些是上游样例中的读数，两个最大值可能来自不同激活。想看一次尖峰的前后过程，保存跟踪文件，按 CPU 和 Activation ID 配对再算。[rtla 实测示例](https://docs.kernel.org/tools/rtla/rtla-timerlat-top.html#example)

板上如果经常看到 IRQ 列和线程列一起抬升，我会先追定时 IRQ 之前的活动。若 IRQ 读数稳定、线程的尾部拉长，先看采样 CPU 上的线程和其他 IRQ。具体怎么配对见 [timerlat 跟踪笔记](../timerlat-latency-tracer/)。

[返回测试工具选型总览](../test-tools-overview/)
