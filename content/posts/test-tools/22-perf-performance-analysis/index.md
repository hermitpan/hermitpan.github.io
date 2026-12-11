---
title: "perf：计数器、热点和调度等待"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "perf-performance-analysis"
weight: 51
description: "分开使用 perf stat、record 和 sched 分析执行成本及调度延迟。"
summary: "分开使用 perf stat、record 和 sched 分析执行成本及调度延迟。"
tags: ["性能剖析","调度"]
categories: ["Linux"]
toc: true
---

## 先量化执行成本

使用与目标内核和架构适配的 perf 版本。`perf list` 查看可用事件。先用软件事件建立可复现的基线，再按 PMU 支持情况加入 cycles 等硬件事件。

```sh
perf stat -r 3 -e task-clock,context-switches,cpu-migrations,page-faults -- ./demo --test
perf record -o demo-hotspots.data -g -- ./demo --test
perf report -i demo-hotspots.data
```

## 从热点到调用链

`perf stat` 汇总运行成本，`perf report` 根据采样定位热点。保留符号并核对调用链展开方式。对于多个硬件计数器同时采集的场景，查看事件是否复用以及实际采样时间比例。内核访问权限、PMU 和虚拟化会影响事件可用性。[perf stat 手册源码](https://github.com/torvalds/linux/blob/master/tools/perf/Documentation/perf-stat.txt)

## 查线程何时获得 CPU

在独立台架短时记录调度事件，再按异常 TID 检查。`timehist` 中的调度延迟描述可运行后到获得 CPU 的等待，结合记录中的运行时间和任务状态分析。

```sh
sudo perf sched record -o demo-sched.data -- sleep 5
sudo perf sched timehist -i demo-sched.data
```

在这 5 秒内从另一终端复现目标工作负载。保存事件、数据文件、符号、内核版本和测试窗口。[perf sched 手册源码](https://github.com/torvalds/linux/blob/master/tools/perf/Documentation/perf-sched.txt)

## 先找热点，再解释 CPU 时间去哪儿

服务在重复的本地测试请求期间跑 10 秒计数：

```sh
sudo perf stat -p "$(pidof my-service)" -e cycles,instructions,context-switches -- sleep 10
sudo perf record -g -p "$(pidof my-service)" -- sleep 10
sudo perf report
```

演示计数中 10 秒采到 12 亿 cycles 和 18 亿 instructions，IPC 为 1.5。IPC 低不等于必然是内存瓶颈，要接着看采样热点和 cache-misses 等事件是否受本机 PMU 支持。保留 perf 版本、采样丢失数和权限配置。实时分析时缩短窗口，用 [timerlat](../timerlat-latency-tracer/) 单独查尾延迟。

[返回测试工具选型总览](../test-tools-overview/)
