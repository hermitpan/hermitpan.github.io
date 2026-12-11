---
title: "gdbserver：通过隔离网络远程调试"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "gdbserver-remote-debugging"
weight: 62
description: "把 GDB 调试会话连接到目标设备上的 gdbserver。"
summary: "把 GDB 调试会话连接到目标设备上的 gdbserver。"
tags: ["GDB","远程调试"]
categories: ["Linux","嵌入式系统"]
toc: true
---

## 目标板上只带运行文件

板上放 `demo` 和能在目标架构运行的 `gdbserver`。开发机留同一构建的带符号 ELF、交叉 GDB 和 sysroot。下面假设板卡已在隔离调试网络，且仅允许开发机访问端口。`gdbserver` 的常规 TCP 调用不使用 `host:port` 中的 host 来收窄监听接口，访问范围由隔离网络或防火墙控制。[GNU GDB 的 gdbserver 手册](https://sourceware.org/gdb/current/onlinedocs/gdb.html/Server.html)

```sh
gdbserver --once :2345 ./demo --test
```

开发机启动与目标架构匹配的调试器，再连接实际板卡地址。这里的 `192.0.2.20` 是示例。

```sh
arm-linux-gnueabihf-gdb ./demo
```

```gdb
set sysroot /path/to/target-sysroot
target remote 192.0.2.20:2345
break main
continue
info threads
thread apply all bt
```

## 调试版停到哪儿了

演示记录里，`break main` 停在 `demo.c:18`，放行到工作线程后抓到三个线程，主线程等在 `pthread_join`，其中一个工作线程位于 `read`。我会先看等待输入的线程有没有读到请求数据，再去查主线程的退出路径。若库栈只显示 `??`，先确认 sysroot 中的库与板卡一致。结束后检查 `gdbserver` 和目标进程的状态。断点会改变时序，测时延的轮次单独跑。

[返回测试工具选型总览](../test-tools-overview/)
