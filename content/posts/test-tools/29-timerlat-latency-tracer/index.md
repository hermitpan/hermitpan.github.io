---
title: "timerlat：硬中断与线程延迟分解"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "timerlat-latency-tracer"
weight: 58
description: "分析周期性定时唤醒并分开观察 IRQ 处理延迟和线程延迟。"
summary: "分析周期性定时唤醒并分开观察 IRQ 处理延迟和线程延迟。"
tags: ["timerlat","IRQ","实时性"]
categories: ["Linux","嵌入式系统"]
toc: true
---

## 先把起点写在记录上

定时器的期望到期时刻记作 `T0`。每次激活会上报定时 IRQ 内的采样点 `Tirq` 和测量线程开始运行后的采样点 `Tthread`。输出的两列是 `Tirq - T0` 和 `Tthread - T0`。同一 CPU、同一个 Activation ID 才可相减。差值覆盖两个采样点之间的 IRQ 余下部分、线程唤醒和调度等时间。[内核 timerlat tracer 文档](https://docs.kernel.org/trace/timerlat-tracer.html)

## 一次尖峰怎么留下来

在板上先用短窗口看平均值和最大值，再加阈值留跟踪。这里用可用的 CPU 2，`-T 40` 表示线程延迟超过 40 μs 时停止，`--trace=timerlat.txt` 保存跟踪。可以先看本机 `rtla timerlat top --help` 确认参数。

```sh
sudo rtla timerlat top -c 2 -d 30s -q -T 40 --trace=timerlat.txt
```

`timerlat.txt` 留下后，搜同一 CPU 的 `irq timer_latency`、`thread timer_latency` 及周围的 `irq_noise` 和 `thread_noise`。上游文档里，CPU 5 的激活 `402268` 分别报 13,585 ns 和 39,960 ns，两个采样点差 26.375 μs。中间还有一条 `qxl` 的 IRQ 记录，持续 7,139 ns。跟着这条往前后翻，比单抄一个最大值容易复盘。[上游跟踪样例](https://docs.kernel.org/trace/timerlat-tracer.html)

板卡指标若按外设输入到输出定义，继续用 [GPIO 边沿测量](../periodic-jitter-measurement/) 把外设起点加进去。

[返回测试工具选型总览](../test-tools-overview/)
