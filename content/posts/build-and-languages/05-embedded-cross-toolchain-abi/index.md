---
title: "交叉工具链：ARM32、AArch64、libc 和 sysroot"
date: 2026-12-11T13:00:00+08:00
draft: false
slug: "embedded-cross-toolchain-abi"
weight: 74
description: "用一个 C 程序核对编译前缀、ELF 架构、动态解释器和目标库。"
summary: "用一个 C 程序核对编译前缀、ELF 架构、动态解释器和目标库。"
categories: ["Linux","嵌入式系统"]
tags: ["GCC","交叉编译","ABI","sysroot"]
toc: true
---

## 交叉编译有三方：开发机、目标板、工具链

`gcc` 跑在开发机，生成的 ELF 要在板上执行。开发机是 x86_64 时直接跑 `gcc hello.c`，一般得到 x86-64 文件。Linux 主核常见的前缀如下，实际名字由 SDK 决定。

| 目标类型 | 常见前缀举例 | 先核对 |
| --- | --- | --- |
| AArch64 Linux 用户态 | `aarch64-linux-gnu-` | 目标为 AArch64，动态加载器与 libc 匹配 |
| 32 位 ARM Linux 用户态 | `arm-linux-gnueabihf-` | 目标确实是 hard-float ABI，且 Sysroot 与板上匹配 |
| 32 位 ARM Linux 其他 ABI | `arm-linux-gnueabi-` 或厂商前缀 | 查目标 ABI。`softfp` 可以使用硬件浮点指令，传参方式仍与 `hard` 不同 |
| Cortex-M 裸机或 RTOS | 常见 `arm-none-eabi-` | 按板商工程选内核、启动代码和链接脚本 |
| RISC-V 实时核 | 以厂商固件 SDK 为准 | 确认 XLEN、ISA 扩展、ABI、启动地址和镜像格式 |

Buildroot 的前缀里经常带供应商字段，或出现 `musl` 等字样。Ubuntu 上通用交叉 GCC 适合做匹配发行版的入门练习。实际项目优先拿目标系统那次构建导出的 SDK，尤其是用厂商多媒体库、旧 glibc 或 musl 时。`ARCH=arm` / `arm64` 是内核构建参数，和应用编译器前缀不是同一项。[GCC ARM 选项](https://gcc.gnu.org/onlinedocs/gcc/ARM-Options.html)

## 先从目标板拿三样东西

串口上运行 `uname -m`、`uname -r`、`cat /etc/os-release`。再取一个目标镜像里已知**动态链接**的程序到开发机检查：

```sh
file board-program
readelf -h board-program
readelf -l board-program | grep -i interpreter
readelf -A board-program
```

`uname -m` 告诉你内核看到的机器类型，也可能跑着兼容用户态。ELF 的 Class 和 Machine 直接说明这个程序的位数与架构。`-l` 看动态加载器，典型 glibc ARM hard-float 镜像用 `/lib/ld-linux-armhf.so.3`，典型 glibc AArch64 用 `/lib/ld-linux-aarch64.so.1`。ARM32 可对照 `readelf -A` 的 VFP 参数属性。若取到的是静态 BusyBox，就换另一个动态程序核实，别从没有解释器的 ELF 猜 libc。[GNU readelf 手册](https://sourceware.org/binutils/docs/binutils/readelf.html)

## hello 编出来，还要看它依赖什么

```c
#include <stdio.h>

int main(void)
{
    puts("hello from target Linux");
    return 0;
}
```

示例用 Debian/Ubuntu 的 AArch64 GNU 工具链编译。板卡为 ARM32 或厂商定制镜像时，换成**配套 SDK**的命令，Yocto SDK 还应保留环境脚本为编译器设置的选项。

```sh
sudo apt install gcc-aarch64-linux-gnu libc6-dev-arm64-cross binutils
compiler=aarch64-linux-gnu-gcc
"$compiler" -dumpmachine
"$compiler" -print-sysroot
"$compiler" -O2 -Wall -o hello hello.c
file hello
readelf -l hello | grep -i interpreter
readelf -d hello | grep NEEDED
readelf --version-info hello | grep GLIBC
```

预期 `file` 报 `ELF 64-bit` 和 `ARM aarch64`，动态解释器与板卡同类程序一致。把 `hello` 放到测试板可执行目录，用 `./hello` 看到上面的打印且退出码为 0，才算过这一关。Sysroot 是**开发机上的目标文件树**，含头文件、链接用库和启动对象。工具链的 `-print-sysroot` 输出要和 SDK 的实际搜索路径一起看；系统包有时报告 `/`，不代表应该给 CMake 手动指定主机根目录。

## 报错先从这几行查

| 现场 | 下一步 |
| --- | --- |
| `Exec format error` | 查 ELF Machine / Class、内核是否支持对应用户态 |
| 文件存在，执行却报 `not found` | 查动态 ELF 的解释器在板上是否存在。若是脚本，另查 shebang、路径和换行 |
| `GLIBC_2.x not found` | 查程序所需符号版本，回到目标镜像的 SDK 重新构建，别直接替换板上 libc |
| 链接报 `file in wrong format` | 多半混进了开发机库，查链接行和库 ELF，不要靠修改后缀排查 |

C++ 还要对照 libstdc++ 和 `GLIBCXX_*` 版本。项目依赖多时，用 [CMake 交叉构建笔记](../cmake-cross-build-arm/) 固定搜索路径。

[回到系统方案选型总览](../embedded-linux-build-overview/)
