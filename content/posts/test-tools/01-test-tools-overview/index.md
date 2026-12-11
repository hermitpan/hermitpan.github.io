---
title: "测试工具总览：遇到问题先翻哪一篇"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "test-tools-overview"
weight: 30
description: "从网口、进程和内核，到实时调度与板级测量，按现场问题选择测试工具。"
summary: "从网口、进程和内核，到实时调度与板级测量，按现场问题选择测试工具。"
tags: ["排障","测试工具","实时性"]
categories: ["Linux","MCU","嵌入式系统"]
toc: true
---

这组笔记从现场问题找工具。比如网口掉到百兆，先翻 ethtool；端口连得上却不回数据，再看 ss 和抓包；周期任务偶发超时，先想清楚要量的是哪两个时刻。

以下命令以 Linux 测试机或自有板卡为例。每篇记了用在哪里、如何重跑、从输出里读什么。标为“演示”的数字用来练习判断；本机测量和上游实测样例另注明来源。表里的工具名可以直接点进去。

## 网络通了没，包走哪儿

| 工具或笔记 | 什么时候翻这篇 |
| --- | --- |
| [ethtool](../ethtool-guide/) | 核对协商速率、双工、驱动、卸载功能和网卡计数变化 |
| [ip](../ip-network-diagnostics/) | 用 iproute2 核对网络接口、源地址、下一跳和邻居解析 |
| [ss](../ss-socket-diagnostics/) | 从监听地址、连接状态、收发队列及 TCP 内部信息定位网络程序问题 |
| [ping](../ping-rtt-diagnostics/) | 用 ICMP 检查测试对端可达性、往返时间和丢包分布 |
| [tcpdump](../tcpdump-packet-capture/) | 用捕获过滤器限定自有测试流量，保存报文并检查抓包丢弃 |
| [Wireshark](../wireshark-pcap-analysis/) | 使用显示过滤器、TCP 流和时间参考分析抓包文件 |
| [iperf3](../iperf3-throughput-testing/) | 在自有测试两端测 TCP 吞吐与 UDP 丢包，核对带宽和测试方向 |
| [can-utils](../can-utils-socketcan/) | 用 candump 检查 CAN 报文，在 vcan 上复现 SocketCAN 收发 |

## 进程出错了，卡在什么地方

| 工具或笔记 | 什么时候翻这篇 |
| --- | --- |
| [GDB](../gdb-debugging-guide/) | 在有符号的本地程序或 core 文件上检查断点、线程栈和变量 |
| [strace](../strace-syscall-diagnostics/) | 用时间戳和返回值定位打开文件、等待事件和调用失败 |
| [Valgrind](../valgrind-memcheck-guide/) | 用 Memcheck 重放用户态程序的内存错误，并区分泄漏类型 |
| [journalctl](../journalctl-service-logs/) | 按启动、服务和故障窗口检索 systemd 日志 |
| [dmesg](../dmesg-kernel-logs/) | 从设备枚举、驱动探测和内核错误中提取复现证据 |
| [lsof](../lsof-open-files/) | 用进程号核对打开的日志、设备节点和文件系统对象 |
| [ltrace](../ltrace-library-calls/) | 观察程序与动态库接口交互，补充系统调用轨迹 |
| [gdbserver](../gdbserver-remote-debugging/) | 把 GDB 调试会话连接到目标设备上的 gdbserver |
| [addr2line](../addr2line-symbolized-backtraces/) | 结合匹配符号文件将程序地址还原到源码行 |
| [readelf](../readelf-elf-inspection/) | 只读检查目标 ELF 的架构、程序段、动态依赖和符号信息 |
| [objdump](../objdump-binary-disassembly/) | 反汇编目标 ELF 并检查函数、重定位和目标指令 |

## CPU、内存和存储有没有被打满

| 工具或笔记 | 什么时候翻这篇 |
| --- | --- |
| [top](../top-system-monitoring/) | 用进程和线程视图识别负载异常，结合采样历史解读瞬时热点 |
| [vmstat](../vmstat-resource-overview/) | 从短周期采样关联 CPU、运行队列、内存和块设备活动 |
| [pidstat](../pidstat-process-statistics/) | 按 PID 记录线程 CPU、缺页、I/O 和上下文切换 |
| [iostat](../iostat-storage-diagnostics/) | 用设备吞吐、await 和队列长度解释块 I/O 抖动 |
| [sar](../sar-system-history/) | 使用 sysstat 归档回看 CPU、内存、设备和网络趋势 |
| [fio](../fio-storage-benchmark/) | 用独立测试文件定义块大小、访问模式和并发，记录存储延迟 |
| [stress-ng](../stress-ng-load-testing/) | 生成限定规模的 CPU 或内存负载，为实时和系统回归提供对照工况 |

## 系统里到底发生了什么

| 工具或笔记 | 什么时候翻这篇 |
| --- | --- |
| [perf](../perf-performance-analysis/) | 分开使用 perf stat、record 和 sched 分析执行成本及调度延迟 |
| [ftrace](../ftrace-kernel-tracing/) | 用独立 tracefs 实例记录调度和 IRQ 事件，按测点解释延时 |
| [trace-cmd](../trace-cmd-event-recording/) | 用 trace-cmd 打包调度和 IRQ 轨迹，离线分析并核对丢事件 |
| [bpftrace](../bpftrace-observability/) | 使用稳定的 tracepoint 与聚合 map，对调度事件做限定时长的统计 |

## 实时延迟、噪声和抖动

| 工具或笔记 | 什么时候翻这篇 |
| --- | --- |
| [cyclictest](../cyclictest-periodic-latency/) | 用周期定时线程观测唤醒延迟分布，记录直方图、运行时长和线程配置 |
| [rtla](../rtla-osnoise-timerlat/) | 分别观测 CPU 非自愿噪声、timerlat 中断处理与线程唤醒阶段 |
| [osnoise](../osnoise-scheduling-noise/) | 用 OSNOISE 分析 CPU 非自愿噪声的持续时间和类型 |
| [timerlat](../timerlat-latency-tracer/) | 分析周期性定时唤醒并分开观察 IRQ 处理延迟和线程延迟 |
| [周期抖动测量](../periodic-jitter-measurement/) | 用示波器、逻辑分析仪或 MCU 定时器捕获边沿，再与 Linux 软件测量对照 |

## 到了板子上，拿什么量

| 工具或笔记 | 什么时候翻这篇 |
| --- | --- |
| [PulseView](../pulseview-logic-analyzer/) | 用逻辑分析仪核对引脚时序、协议数据和板级周期 |
| [OpenOCD](../openocd-mcu-debugging/) | 用 OpenOCD 和交叉 GDB 接入测试 MCU，查看断点、寄存器和栈 |
| [libgpiod](../libgpiod-gpio-edge-events/) | 用 libgpiod v2 查引脚占用、监控边沿和验证输入脉冲 |

## 三条常用排查路线

- **以太网偶发掉速**：用 [ethtool](../ethtool-guide/) 抄下协商速率和错误计数。用 [ip](../ip-network-diagnostics/) 确认业务路由和源地址，再用 [iperf3](../iperf3-throughput-testing/) 分方向量吞吐。如果只是一个连接慢，[ss](../ss-socket-diagnostics/) 先看队列，缩小范围后再用 [tcpdump](../tcpdump-packet-capture/) 留包。
- **进程启动失败或不回应**：先翻 [journalctl](../journalctl-service-logs/) 找失败时间，用 [strace](../strace-syscall-diagnostics/) 看路径、返回值和等待，能复现的话再用 [GDB](../gdb-debugging-guide/) 看线程栈。IoT 板存储较小时，跟踪先从几秒、小范围开始。
- **1 ms 任务偶发超时**：用 [cyclictest](../cyclictest-periodic-latency/) 看唤醒迟到的尾部，用 [rtla](../rtla-osnoise-timerlat/) 和 [ftrace](../ftrace-kernel-tracing/) 查出波动时 CPU 在做什么。需验收实际引脚周期或输入到输出时延，按 [板级实测笔记](../periodic-jitter-measurement/) 接仪器，另保存边沿数据。

## 我会留下哪些原始记录

每轮至少记板卡和内核版本、工具命令、CPU 或接口、采样时长、后台负载、原始输出。对照轮一次改一项。如果只写“最大 32 μs”，过几天就想不起来 32 μs 是周期偏差、唤醒迟到，还是 GPIO 响应。把起止测点和单位写在数字旁边，原始数据另存。
