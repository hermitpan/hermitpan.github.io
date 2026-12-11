---
title: "ftrace：调度事件与 IRQ 处理时间"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "ftrace-kernel-tracing"
weight: 52
description: "用独立 tracefs 实例记录调度和 IRQ 事件，按测点解释延时。"
summary: "用独立 tracefs 实例记录调度和 IRQ 事件，按测点解释延时。"
tags: ["内核跟踪","IRQ","调度"]
categories: ["Linux"]
toc: true
---

## 检查 tracefs 支持

在目标板上确认 `/sys/kernel/tracing` 已挂载，检查 `available_events` 与 `available_tracers`。示例在专用实例中记录 3 秒调度和 IRQ 事件，在另一终端复现工作负载。

```sh
sudo sh <<'SH'
set -eu
trace_dir=/sys/kernel/tracing/instances/blog-ftrace
mkdir "$trace_dir"
trap 'rmdir "$trace_dir"' EXIT
echo 0 > "$trace_dir/tracing_on"
for event in sched/sched_wakeup sched/sched_switch irq/irq_handler_entry irq/irq_handler_exit; do
  echo 1 > "$trace_dir/events/$event/enable"
done
echo 1 > "$trace_dir/tracing_on"
sleep 3
echo 0 > "$trace_dir/tracing_on"
cat "$trace_dir/trace"
for stats in "$trace_dir"/per_cpu/cpu*/stats; do
  grep -E '^(overrun|dropped events):' "$stats" || true
done >&2
SH
```

## 配对事件后计算

按目标 TID 将 `sched_wakeup` 与后续 `sched_switch` 的 `next_pid` 对齐，得到该次唤醒到 CPU 切入的等待。注意任务可能迁移，跨 CPU 计算需确认所选 trace clock 的同步性和事件有无丢失。[内核 ftrace 文档](https://docs.kernel.org/trace/ftrace.html)

在同一 CPU 和 IRQ 上配对 `irq_handler_entry` 与 `irq_handler_exit`，得到该处理区间的时长。测外设信号出现到 CPU 执行首条处理逻辑要另外定义起点，可用输入与 ISR GPIO 标记核对。PREEMPT_RT 场景下还应观测 IRQ 线程的调度。[内核 IRQ tracepoint 文档](https://docs.kernel.org/core-api/tracepoint.html)

## 校验采集开销

对比开关跟踪的两轮结果，并查看每 CPU 缓冲区统计。记录的事件越多，采集开销和溢出的可能性越高。偶发峰值复现时缩小事件、CPU 与时间窗。

## 一次唤醒等了多久

以脚本输出的两条同 TID 事件为例，下面是时间戳演示：

```text
12.000000: sched_wakeup: comm=control pid=4321 prio=120 target_cpu=002
12.000010: sched_switch: ... ==> next_comm=control next_pid=4321 next_prio=120
```

这两个时刻以秒为单位，差约 10 μs。只有两个事件都对应同一个目标任务时，这个差值才有意义。ftrace 事件采集自身有成本，先用短窗口验证没有丢事件，再保留触发前后记录。

[返回测试工具选型总览](../test-tools-overview/)
