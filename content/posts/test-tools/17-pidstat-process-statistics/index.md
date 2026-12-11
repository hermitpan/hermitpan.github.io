---
title: "pidstat：按进程与线程采集资源"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "pidstat-process-statistics"
weight: 46
description: "按 PID 记录线程 CPU、缺页、I/O 和上下文切换。"
summary: "按 PID 记录线程 CPU、缺页、I/O 和上下文切换。"
tags: ["sysstat","线程"]
categories: ["Linux"]
toc: true
---

## 选择进程及统计项

把 `1234` 替换为本地测试程序 PID。根据问题选择 `-u`、`-r`、`-d` 或 `-w`。`-t` 可展开线程。

```sh
pidstat -t -u -w -p 1234 1 10
pidstat -r -d -p 1234 1 10
```

自愿上下文切换常涉及等待或主动阻塞，非自愿切换可出现在抢占等调度场景。定位某个慢周期还需核对调度轨迹中的实际唤醒和切入时刻。[sysstat 的 pidstat 手册](https://github.com/sysstat/sysstat/blob/master/man/pidstat.1)

## 按事件密度缩小问题

对照输入速率找资源跃升窗口。某线程 CPU 升高后，用采样剖析找执行热点。主缺页频繁时核对内存压力和访问路径。发生 I/O 时，结合块设备观测分辨进程行为与设备层拥塞。

## 保存对照条件

记录 PID、线程名称、软件版本与采样间隔。进程重启后 PID 会变化，前后数据可用工作负载和线程职责对齐。

## 看周期任务有没有被抢走 CPU

记录目标 PID 的上下文切换和 CPU 变化：

```sh
pidstat -w -u -r -p "$(pidof my-service)" 1 10
```

演示采样里 voluntary context switch 约 20 次/s，involuntary 从 2 次/s 升到 480 次/s，同一段 CPU 使用率降至 35%。这只能说明切出明显增多，具体谁抢走时间要继续查调度事件、运行队列和线程亲和。记录进程重启前后的 PID，别把两轮样本混在一行里。

[返回测试工具选型总览](../test-tools-overview/)
