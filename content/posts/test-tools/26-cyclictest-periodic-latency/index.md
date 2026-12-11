---
title: "cyclictest：周期唤醒延迟与直方图"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "cyclictest-periodic-latency"
weight: 55
description: "用周期定时线程观测唤醒延迟分布，记录直方图、运行时长和线程配置。"
summary: "用周期定时线程观测唤醒延迟分布，记录直方图、运行时长和线程配置。"
tags: ["cyclictest","周期抖动","实时性"]
categories: ["Linux","嵌入式系统"]
toc: true
---

## 1 ms 周期怎么跑

用 cyclictest 看定时线程醒来后，隔多久才真正拿到 CPU。对比 BSP、内核配置或 IRQ 亲和时好用。先用 `uname -r`、`cyclictest --version` 和 `lscpu -e` 记下测试条件。下面以可用的 CPU 2 为例，跑一个 FIFO 80 的线程。优先级按板上任务配置调整。

```sh
sudo cyclictest -a 2 -t 1 -i 1000 -D 40s -y fifo -p 80 -m -q -h 1000 > idle.txt
```

`-i 1000` 是 1,000 μs，也就是 1 ms。`-m` 锁定进程内存。`-h 1000` 的直方图上限是 1,000 μs。保持这些参数不变，再启动板上实际使用的采集或网络任务，把第二轮存为 `loaded.txt`。比较 `Cycles`、最大值、直方图和 `Histogram Overflows`。[cyclictest 上游手册](https://git.kernel.org/pub/scm/utils/rt-tests/rt-tests.git/plain/src/cyclictest/cyclictest.8)

## 中位数没变，尾部变了

下面是演示数据。假设项目暂定唤醒延迟上限 100 μs。

| 40 s 窗口 | 样本 | P50 | P99 | 最大值 | 超过 100 μs | 直方图溢出 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 空闲 | 40,000 | 5 μs | 12 μs | 34 μs | 0 | 0 |
| 后台采集 | 40,000 | 5 μs | 19 μs | 176 μs | 4 | 0 |

累计每个桶的计数，第一次达到样本数的 99% 就读出 P99。这里中位数相同，但带负载的样本已经有 4 次超限。若出现溢出，先把溢出数量记进报告，再调高上限复跑，确保需要的分位数和超限次数可从已记录的桶确认。下一轮可用 [rtla](../rtla-osnoise-timerlat/) 对同一 CPU 和负载抓尖峰。

[返回测试工具选型总览](../test-tools-overview/)
