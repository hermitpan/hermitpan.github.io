---
title: "Valgrind：内存越界、未初始化读与泄漏"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "valgrind-memcheck-guide"
weight: 41
description: "用 Memcheck 重放用户态程序的内存错误，并区分泄漏类型。"
summary: "用 Memcheck 重放用户态程序的内存错误，并区分泄漏类型。"
tags: ["内存调试","Memcheck"]
categories: ["Linux"]
toc: true
---

## 选择可复现的测试输入

用尽量小的输入复现崩溃或异常结果。保留调试符号，确认系统和 CPU 架构受当前 Valgrind 版本支持。

```sh
valgrind --tool=memcheck --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 ./demo --test
```

## 按报错顺序追踪

先看第一处无效读写及相应栈帧，沿分配、访问和释放三个位置追踪。未初始化值问题可借 `--track-origins=yes` 寻找来源。泄漏报告中的 definitely lost 表示定位不到指向相关块起始位置的有效指针，still reachable 表示退出时仍能找到引用，需要结合生命周期策略评估。[Memcheck 手册](https://valgrind.org/docs/manual/mc-manual.html)

## 做回归对照

保存测试输入、构建标识和退出码。在修复后重复同一输入，检查原始错误是否消失。Memcheck 的插桩会显著减速，控制周期与实际吞吐在常规构建上另外测量。

## 泄漏从退出摘要开始找

用 `-g -O0` 构建自己的小程序，运行一轮 Memcheck 并保留完整摘要：

```sh
cc -g -O0 -o leak leak.c
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./leak
```

预期摘要是 `16 bytes in 1 blocks are definitely lost`。定位到 `malloc(16)` 的栈后，先保存返回值，再加 `free(buffer)`，复跑确认这 16 字节消失。优先处理 `Invalid read/write`，再核对可达但未释放的对象。上游入门文档的独立小程序实际记录了 40 字节、1 块确定泄漏，栈回到了分配行。量出的内存大小与申请有关，跟踪耗时也会明显增加。周期延迟另开无跟踪的一轮。[Valgrind 入门文档的输出](https://valgrind.org/docs/manual/quick-start.html)

[返回测试工具选型总览](../test-tools-overview/)
