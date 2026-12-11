---
title: "trace-cmd：录制内核事件与离线回放"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "trace-cmd-event-recording"
weight: 53
description: "用 trace-cmd 打包调度和 IRQ 轨迹，离线分析并核对丢事件。"
summary: "用 trace-cmd 打包调度和 IRQ 轨迹，离线分析并核对丢事件。"
tags: ["内核跟踪","tracefs"]
categories: ["Linux"]
toc: true
---

## 查看可用事件并录制

在测试设备上先使用 `trace-cmd list -e` 检查事件名。另一个终端复现负载，前台只录一个短窗口。

```sh
sudo trace-cmd record -o scheduler.dat   -e sched:sched_wakeup -e sched:sched_switch   -e irq:irq_handler_entry -e irq:irq_handler_exit sleep 5
sudo trace-cmd report -i scheduler.dat > scheduler.txt
```

## 按 CPU、TID 和事件拆解

确认目标线程、唤醒和切入的 CPU，再对齐中断处理区间。短窗口内的事件密度较高时，检查报告中的丢事件提示。扩大缓冲区和减少事件都可能改变测量开销，基准应保持一致。[trace-cmd record 手册](https://www.trace-cmd.org/Documentation/trace-cmd/trace-cmd-record.1.html)

## 归档原始轨迹

保留 `scheduler.dat`、导出的文本、采集指令、内核版本和测试工况。二进制轨迹便于重新过滤和用 KernelShark 浏览，文本适合附在问题报告中。

## 把短时现场存下来离线看

工作负载需要 root 或相应跟踪权限。只记录与这次问题相关的事件并设置短窗口：

```sh
sudo trace-cmd record -o /tmp/irq.dat -e irq:irq_handler_entry -e irq:irq_handler_exit sleep 5
trace-cmd report -i /tmp/irq.dat | head -n 30
```

演示记录中同一个 IRQ 入口到出口相隔 18 μs。匹配同一个 CPU 和 IRQ 号计算处理区间，别拿相邻但不同 IRQ 的时间戳相减。还要检查 trace 输出里的 missed events，离线回放时归档内核版本和事件列表。

[返回测试工具选型总览](../test-tools-overview/)
