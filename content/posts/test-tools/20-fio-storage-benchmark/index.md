---
title: "fio：存储吞吐、IOPS 与延迟分位数"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "fio-storage-benchmark"
weight: 49
description: "用独立测试文件定义块大小、访问模式和并发，记录存储延迟。"
summary: "用独立测试文件定义块大小、访问模式和并发，记录存储延迟。"
tags: ["存储压测","IOPS"]
categories: ["Linux"]
toc: true
---

## 定义工作负载

使用测试分区内专用目录，保证空间充足。先初始化专用文件，再用同一文件做只读随机读取。示例不会指向裸设备。测试前检查当前目录，选一个可删除的专用文件名。

```sh
fio --name=prepare --filename=./fio-test.bin --size=128M --rw=write --bs=128k --ioengine=psync --direct=1 --end_fsync=1
fio --readonly --name=read-test --filename=./fio-test.bin --size=128M --rw=randread --bs=4k --ioengine=psync --direct=1 --iodepth=1 --time_based --runtime=15 --group_reporting --output-format=json --output=fio-read.json
```

## 报告吞吐与尾延迟

同时看 IOPS、带宽、延迟分位数和运行时间。`clat` 用于观察完成延迟。这个同步引擎案例的队列深度为 1，测试深队列时选择支持相应行为的异步引擎并核对实际深度分布。[fio 官方文档](https://fio.readthedocs.io/en/latest/fio_doc.html)

## 保持前后条件一致

对比时固定文件系统、挂载选项、预处理、块大小和访问模式。`direct=1` 需文件系统支持，并应核对对齐。记录介质温度、写入历史和空闲空间，对运行时回写尖峰另采设备侧统计。

## 上游有个平均 4 ms、P99 却 43 ms 的案例

fio 文档有一份 2017 年客户端写入记录：88 IOPS、623 KiB/s，完成延迟（`clat`）P50 为 0.416 ms、P99 为 43.779 ms、平均约 4.019 ms。数据来自上游的写入样例，前面的随机读是另一套配置。这个差距能说明为什么留报告时要把平均值和尾部都抄下来。[fio 上游输出示例](https://fio.readthedocs.io/en/latest/fio_doc.html)

如果板上的并发读潜在有排队，可在同一份测试文件上换 `--ioengine=libaio --iodepth=16`，看实际队列深度分布和 P99。单独记录异步引擎，别误算成同一负载对照。

[返回测试工具选型总览](../test-tools-overview/)
