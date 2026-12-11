---
title: "bpftrace：短时聚合内核事件"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "bpftrace-observability"
weight: 54
description: "使用稳定的 tracepoint 与聚合 map，对调度事件做限定时长的统计。"
summary: "使用稳定的 tracepoint 与聚合 map，对调度事件做限定时长的统计。"
tags: ["eBPF","内核跟踪"]
categories: ["Linux"]
toc: true
---

## 核对内核和探针

需要内核的 BPF 与 tracing 支持和相应权限。优先使用当前机器存在的 tracepoint，先枚举再观察。下面例子在 5 秒后退出。

```sh
sudo bpftrace -l 'tracepoint:sched:sched_switch'
sudo bpftrace -e '
tracepoint:sched:sched_switch { @switches[comm] = count(); }
interval:s:5 { exit(); }
'
```

## 按统计口径解释

示例按事件上下文的线程名聚合切换次数，同名线程可能被合并。线程名和次数可用于筛选观察对象，单个任务的唤醒等待要配对唤醒和切入事件。查看探针的参数布局时使用 `bpftrace -lv 'tracepoint:sched:sched_switch'`。[bpftrace 文档](https://bpftrace.org/docs/)

## 限制观察范围

先确认事件频率，再决定按 CPU、TID 或进程组筛选。保存采样时间、脚本和工具版本，核对退出提示与丢失数据。对业务尖峰还原顺序时，另行采集短时原始事件。

## 先对同一个 tracepoint 聚合计数

生产板先确认内核 BTF、tracepoint 和 bpftrace 权限。先把 `1234` 换成自己的测试进程 PID，观察一个 10 秒窗口：

```sh
sudo bpftrace -e 'tracepoint:syscalls:sys_enter_read /pid == 1234/ { @start[tid] = nsecs; } tracepoint:syscalls:sys_exit_read /@start[tid]/ { @read_us = hist((nsecs - @start[tid]) / 1000); delete(@start[tid]); } interval:s:10 { exit(); }'
```

演示直方图里大多数 read 在 8 μs 以内，少数落在 128–255 μs。直方图先指出需要放大的时间档，随后用短 trace 关联调用上下文。不同内核的 tracepoint 字段可能变化，先在测试机验证语法和开销。

[返回测试工具选型总览](../test-tools-overview/)
