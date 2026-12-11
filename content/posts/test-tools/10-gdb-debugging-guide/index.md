---
title: "GDB：断点、线程与崩溃栈"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "gdb-debugging-guide"
weight: 39
description: "在有符号的本地程序或 core 文件上检查断点、线程栈和变量。"
summary: "在有符号的本地程序或 core 文件上检查断点、线程栈和变量。"
tags: ["调试","崩溃分析"]
categories: ["Linux"]
toc: true
---

## 准备符号与目标版本

用带调试信息的构建复现问题，常见 C/C++ 编译选项为 `-g -Og`。保留与目标程序及共享库匹配的调试符号。分析发行版或板卡 core 时，先核对目标架构、可执行文件版本和库版本。

## 手边没有工程，先拿这段练习

把下面存成 `demo.c`。`state` 从 40 加到 42，退出码应该是 0。这个程序可以练断点、观察点和调用栈，先不要用优化后的发布文件。

```c
static int state = 40;

static void advance(int step)
{
    state += step;
}

int main(void)
{
    advance(2);
    return state == 42 ? 0 : 1;
}
```

```sh
cc -g -O0 -o demo demo.c
gdb -q ./demo
```

进 GDB 后执行 `start`、`watch state`、`continue`。预期观察点报告旧值 40、新值 42。`bt` 里能分别找到 `advance` 和 `main` 两帧。当前帧用 `info args` 看 `step`，用 `up` 回到调用方。

## 换成实际的多线程程序

对可由你启动的程序使用 `gdb --args ./demo --test`，在 GDB 提示符中执行以下命令。

```gdb
break main
run
info threads
thread apply all bt
frame 0
info locals
continue
```

用 `bt full` 保留栈帧和局部变量。变量显示 `<optimized out>` 时，结合构建设置和反汇编解释。远程板卡的主机 GDB 需要兼容目标架构，另准备与板卡匹配的符号和 sysroot。[GNU GDB 手册](https://sourceware.org/gdb/current/onlinedocs/gdb.html/)

## 离线复盘

运行 `gdb ./demo ./core.demo` 进入 core 分析，记录崩溃信号、当前线程和全线程栈。断点或附加调试会停止目标线程，应在独立测试环境复现涉及实时输出的故障。

## 服务没继续跑，先看线程停在哪

在带调试符号的同版程序启动 GDB，复现后执行 `info threads` 和 `thread apply all bt full`。演示输出是线程 1 卡在 `pthread_cond_wait`，线程 2 在等一把互斥锁。下一步检查条件变量等待循环和持锁期间的阻塞调用，别从单帧栈就断言是死锁。

共享库没有函数名时补上同版 sysroot 和符号包。保留 GDB 版本、目标 ELF build ID、完整线程栈和复现步骤。停在断点会冻结部分线程，周期抖动测量不要沿用这次带断点的时序。

[返回测试工具选型总览](../test-tools-overview/)
