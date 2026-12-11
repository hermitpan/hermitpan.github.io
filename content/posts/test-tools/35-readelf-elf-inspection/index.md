---
title: "readelf：ELF 架构、段和调试信息"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "readelf-elf-inspection"
weight: 64
description: "只读检查目标 ELF 的架构、程序段、动态依赖和符号信息。"
summary: "只读检查目标 ELF 的架构、程序段、动态依赖和符号信息。"
tags: ["ELF","交叉编译"]
categories: ["Linux","嵌入式系统"]
toc: true
---

## 先确认二进制格式

```sh
file ./demo
readelf -h ./demo
readelf -l ./demo
readelf -d ./demo
readelf -n ./demo
```

ELF header 可确认字长、端序、机器架构和类型。程序头的 LOAD 段描述装载，INTERP 和 dynamic section 有助于识别解释器及依赖。note section 通常可查 build ID。资源受限设备上也可使用目标工具链提供的交叉版本。[GNU binutils readelf 手册](https://sourceware.org/binutils/docs/binutils/readelf.html)

## 将 core 与二进制关联

比较崩溃 core 的可执行文件与归档版本 build ID，然后再用 GDB 解栈。分离调试信息时保留 debuglink 和单独符号文件，确认调试文件仍对应当前 ELF。

## 发布后留一份 ELF 头和 Build ID

readelf 读取信息，不修改二进制。它给出 ELF 结构线索，但不验证驱动、外设或运行时行为。

## 交叉编译后先认 ELF 头

把文件命令和 ELF 头都留在构建目录记录：

```sh
file ./demo
readelf -h ./demo
readelf -lW ./demo
readelf -n ./demo
```

示例检查到 64-bit、little-endian、AArch64、PIE executable 和 build ID。若目标是 32 位 ARM hard-float，产物头却显示 AArch64，这份文件不能在目标板直接运行。`readelf -lW` 还能对照 interpreter 和 LOAD 段，检查动态加载器路径和 [addr2line](../addr2line-symbolized-backtraces/) 所需的运行时装载偏移。

[返回测试工具选型总览](../test-tools-overview/)
