---
title: "top：CPU、线程热点与系统负载"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "top-system-monitoring"
weight: 44
description: "用进程和线程视图识别负载异常，结合采样历史解读瞬时热点。"
summary: "用进程和线程视图识别负载异常，结合采样历史解读瞬时热点。"
tags: ["系统监控","CPU"]
categories: ["Linux"]
toc: true
---

## 从总体视图缩到线程

运行 `top` 观察运行队列相关负载、CPU 分项和活跃进程。交互模式中按 `1` 查看每核分布。指定本机测试进程 PID 后，可查看线程视图。

```sh
top -H -p 1234
top -b -d 1 -n 10 > top-samples.txt
```

## 解读负载与 CPU 百分比

Linux 负载平均值涵盖可运行任务和不可中断睡眠任务。负载升高时结合 `vmstat` 的运行、阻塞队列以及 `iostat` 判断原因。在默认的每 CPU 标度下，多线程进程使用多个核时可能超过 100%，显示口径也受交互模式设置影响。[procps-ng 的 top 手册](https://gitlab.com/procps-ng/procps/-/blob/master/man/top.1)

## 保存可比较的样本

将采样间隔、负载窗口、核数和容器限额一起记录。CPU 热点确定到进程后，用 `pidstat` 追踪变化，再用 `perf` 定位热点函数。

## CPU 总占用不高，哪个线程在忙

交互排查按 `1` 展开每核、按 `H` 展开线程、按 `P` 按 CPU 排序。先看 PID 和 TID，再查对应线程栈：

```sh
top -H -p "$(pidof my-service)"
```

演示里 4 核总体闲置约 75%，一个工作线程却吃掉单核 96%。这不是全机 CPU 96%，而是该线程接近占满一个核心。记录采样间隔、线程名和运行时长，再用 `pidstat` 或 `perf record` 查调用位置。

[返回测试工具选型总览](../test-tools-overview/)
