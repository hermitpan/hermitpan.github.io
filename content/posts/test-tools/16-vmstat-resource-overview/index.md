---
title: "vmstat：运行队列、换页和 I/O 等待"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "vmstat-resource-overview"
weight: 45
description: "从短周期采样关联 CPU、运行队列、内存和块设备活动。"
summary: "从短周期采样关联 CPU、运行队列、内存和块设备活动。"
tags: ["系统监控","内存"]
categories: ["Linux"]
toc: true
---

## 采集短周期基线

```sh
vmstat 1 10
```

默认首行的 CPU、I/O 等速率为启动以来的平均值，其后的行反映相邻采样间隔。使用 `r` 观察可运行任务，`b` 观察处于不可中断睡眠的任务，`si` 和 `so` 对应 swap 活动。裸机和容器内的资源视角可能不同。[procps-ng 的 vmstat 手册](https://gitlab.com/procps-ng/procps/-/blob/master/man/vmstat.8)

## 将资源指标组合起来看

`r` 长期偏高且空闲 CPU 低时，结合每 CPU 的任务分布判断调度压力。`b` 与 I/O 活动同步升高时，查看设备等待与业务调用栈。`wa` 是 CPU 时间分类，磁盘队列与请求延迟需另行采样。

## 记录异常前后

保留完整采样行和故障窗口。采样平均值可能平滑掉亚毫秒尖峰，周期线程的峰值和尾延迟应由实时测试或应用时钟记录。

## 先跳过第一行，再看持续值

`vmstat 1 11` 的第一行是开机以来平均值，后十行才是每秒采样。主要看 `r`、`b`、`si/so`、`wa` 和 `st`。

演示中 1 秒采样有三轮 `r` 大于可用 CPU 核数，`si` 连续非零，说明运行队列堆积的同时在换入内存。再用 `free -m` 和 `pidstat -r 1` 对照具体进程。虚拟机的 `st` 高，先查宿主机争用。

[返回测试工具选型总览](../test-tools-overview/)
