---
title: "strace：系统调用、等待与错误码"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "strace-syscall-diagnostics"
weight: 40
description: "用时间戳和返回值定位打开文件、等待事件和调用失败。"
summary: "用时间戳和返回值定位打开文件、等待事件和调用失败。"
tags: ["系统调用","进程调试"]
categories: ["Linux"]
toc: true
---

## 从启动阶段采样

以下命令记录自有程序与子进程。按场景把过滤范围缩到文件、网络或等待，减少日志量和跟踪开销。

```sh
strace -f -ttt -T -e trace=openat,read,write,poll,epoll_wait -o demo.strace ./demo --test
strace -f -c -- ./demo --test
```

## 解读失败与延时

`-ttt` 记录绝对时间，`-T` 显示系统调用持续时间，`-c` 汇总调用次数、错误和时间。一个长时间的 `epoll_wait` 可能符合空闲等待设计。结合文件描述符、返回事件和上层超时判断。看到 `ENOENT` 时，沿调用顺序核对实际访问路径和程序是否随后成功回退。[strace 上游手册](https://strace.io/)

## 观察正在运行的测试进程

知道 PID 后可用 `strace -p PID` 短时附加，结束后观察目标状态。权限和 ptrace 策略由系统决定。记录并控制跟踪开销，准确的延迟指标取自无跟踪基线或独立测点。

## 文件打不开，系统到底试了哪个路径

先用临时目录造出一次路径拼错。两个调用都只读文件，留意最后的返回值：

```sh
work_dir=$(mktemp -d)
printf 'mode=test\n' > "$work_dir/app.conf"
strace -e trace=openat -o "$work_dir/missing.log" cat "$work_dir/ap.conf"
strace -e trace=openat -o "$work_dir/found.log" cat "$work_dir/app.conf"
grep -E 'app?\.conf' "$work_dir/missing.log" "$work_dir/found.log"
```

文件拼错的一轮应该看到 `ENOENT`，文件存在的一轮会返回非负的文件描述符。换成实际服务的命令后，可以带 `-f` 追子进程：

```sh
strace -f -tt -T -e trace=%file -o /tmp/app.strace ./app --config /etc/device/app.conf
```

演示日志里先出现 `openat(..., "/etc/device/app.conf", ...) = -1 ENOENT`，随后程序在 `/etc/app.conf` 成功打开。实际分析时以最后一个返回值和 errno 为准，`ENOENT` 是路径不存在，不是权限拒绝。跟踪会改变时序，文件先落在本地存储，用小范围过滤复现。

[返回测试工具选型总览](../test-tools-overview/)
