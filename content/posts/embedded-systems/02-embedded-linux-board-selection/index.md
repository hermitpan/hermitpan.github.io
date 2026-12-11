---
title: "Linux 主板规格与选型"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "embedded-linux-board-selection"
weight: 3
description: "按计算、内存、显示、网络和 BSP 能力选 Linux 主板，区分芯片规格、载板接口和实测结果。"
summary: "按计算、内存、显示、网络和 BSP 能力选 Linux 主板，区分芯片规格、载板接口和实测结果。"
tags: ["嵌入式 Linux","主板选型","BSP"]
categories: ["嵌入式系统","Linux"]
toc: true
---

[原厂资料与校订](../embedded-glossary-and-references/)

## 1. 处理器、图形与视频

| 项目 | T527（全志） | T153（全志） | RK3588（瑞芯微） | RK3506（瑞芯微） | STM32MP157（ST） |
|---|---|---|---|---|---|
| Linux 应用 CPU | 8× Cortex-A55，64 位；FET527N-C 为 4×1.8 + 4×1.4 GHz | 4× Cortex-A7，32 位，最高 1.6 GHz | 4× Cortex-A76 + 4× Cortex-A55，64 位 | 3× Cortex-A7，32 位；J 最高 1.5 GHz，B 最高 1.6 GHz | 2× Cortex-A7，32 位；A/C 最高 650 MHz，D/F 最高 800 MHz，受温度等级约束 |
| 片内协核 | 玄铁 E906，最高 200 MHz；另有 HiFi4 DSP | 玄铁 E907，最高 600 MHz | 3× Cortex-M0，用于片内子系统；不要默认可加载用户实时固件 | Cortex-M0；原笔记为 200 MHz，实际时钟须核对 BSP | Cortex-M4，最高 209 MHz，带单精度 FPU |
| 制程 | 原笔记为 22 nm，未据所列公开资料确认 | 原笔记为 22 nm，未据所列公开资料确认 | 8 nm | 22 nm | 原笔记为 28 nm，未据所列公开资料确认 |
| 图形 | Mali-G57；T527N 规格为 MC1 | G2D 2D 加速，不按 3D GPU 选型 | Mali-G610 MC4，另有 2D 引擎 | 2D 图形引擎 | 3D GPU，支持 OpenGL ES 2.0 |
| NPU | 2 TOPS（INT8，核对 T527 子型号） | T153MX-BCX 公开规格未列；FET153-S 标为无 | 6 TOPS（INT8） | 无 | 无 |
| 视频与采集 | H.265 最高 4K@60 解码；H.264 最高 4K@30 解码、4K@25 编码；另有 CSI | 集成 CSI、ISP；FET153-S 规格不含通用 VPU | H.265/VP9 最高 8K@60 解码，H.264 最高 8K@30 解码，AV1 最高 4K@60 解码；H.264/H.265 最高 8K@30 编码 | 无通用 VPU；软解能力以编码、码率、分辨率和负载实测 | 有摄像头接口与显示控制器；资料未列通用硬件视频编解码器 |

## 1.1 CPU 能跑多快：A7、A55、A76

选板时我通常先问：是某个线程来不及做完，还是整机并发量上不去？前者先看单线程耗时，后者才看多线程吞吐。GHz 是每秒时钟周期数，同一频率下各核心每个周期能完成的工作量会不同。不同 SoC 的频率上限、缓存、内存和散热也不同。RK3588 的八核里有四个 A76 和四个 A55，和 T527 的八个 A55 不能按核数等量看待。

| CPU 核 | 架构与取舍 | 放到这几款板上怎么理解 |
|---|---|---|
| Cortex-A7 | 32 位 Armv7-A，顺序执行；Arm 的 Dhrystone 参考值为 **1.9 DMIPS/MHz** | RK3506、T153、STM32MP157。先验证采集、协议和轻量 HMI 在并发时能否留出余量，尤其是忙的那一个线程 |
| Cortex-A55 | Armv8.2-A，顺序执行、偏能效 | T527 用八个 A55。飞凌 FET527N-C 的规格是 4×1.8 GHz + 4×1.4 GHz。RK3588 的 A55 适合常驻服务和可以并行分摊的任务 |
| Cortex-A76 | Armv8.2-A，乱序执行、偏单核性能 | 以 Radxa ROCK 5B 为例，RK3588 的 A76 最高 2.4 GHz，A55 最高 1.8 GHz。较重的解析、压缩、编译和软件图像处理优先看 A76 上的单线程耗时 |

[Arm Cortex-A 内核对比表](https://documentation-service.arm.com/static/6659aff18ad83c4754308694) · [Arm A7 的 DMIPS 参考值](https://documentation-service.arm.com/static/6893ad23e7f7ce6150e88d37#page=38) · [飞凌 FET527N-C 规格书](https://www.forlinx.com/activity/FET527N-C_Product_spec.pdf#page=1) · [Radxa ROCK 5B 规格](https://docs.radxa.com/en/rock5/rock5b/getting-started/introduction)

### RK3588：同一块板，先把两个核都放在 1.8 GHz

sbc-bench 作者在同一台 RK3588 设备上，用同一个 Dhrystone 2.1 二进制分别跑两类核心，把 A76 也限制到 1.8 GHz。A55 约 **6,260 DMIPS**，A76 约 **14,538 DMIPS**，这项单线程整数测试约为 **2.32 倍**。Dhrystone 的工作集小，这个比值不能直接套到内存密集型程序。[sbc-bench 原始测试](https://github.com/ThomasKaiser/sbc-bench/blob/master/Benchmarking_some_benchmarks.md#dhrystone--dmips--dmipsmhz)

再看板商 Turing 在 RK1（RK3588、32 GB、Ubuntu 24.04、风扇散热、`performance` governor）的测试。两簇的规格上限不同，A55 1.8 GHz、A76 2.4 GHz。下表为预热后跑三轮的中位结果，和上面的同频测试是两组数据。

| RK1 实测项目 | 四颗 A55 | 四颗 A76 | 八核一起 |
|---|---:|---:|---:|
| Sysbench CPU 整数吞吐 | 1,453 events/s | 3,904 events/s | 5,299 events/s |
| `llama-bench tg256` CPU 生成，Qwen2.5-7B-Instruct Q4_K_M | 1.49 token/s | 5.46 token/s | 3.85 token/s |

同一台机器，开到八核后，整数吞吐比四大核提高约 36%，这次模型生成却降低约 30%。遇到多个线程共用内存或互相等待时，我会把线程数当成单独变量，在实际程序上测一遍。这里的 token/s 是 CPU 生成样例，不是 NPU 成绩。同一来源还记录了一个更贴近开发的数字：RK1 从 eMMC 构建 Linux 6.1 内核，约 **28–32 分钟**，耗时也受配置和存储影响。[Turing RK1 测试配置与原始数据](https://turingpi.com/rk3588-architecture-cpu-gpu-npu-memory/)

### 其他板的数字：先看单位，再看出处

| 板或芯片 | 可参考的数值 | 这是什么口径 |
|---|---|---|
| RK3506B，正点原子 ATK-DLRK3506B | **13,755 CoreMark** | 三核 Cortex-A7 板的社区提交样本，Linux 6.1.99 系列。[样本明细](https://17nas.com/cpu/rk3506b) |
| T153，飞凌 OKT153-S2 | **19,923 CoreMark** | 四核 Cortex-A7 板的社区提交样本，Linux 5.10.198。[样本明细](https://17nas.com/cpu/allwinner-t153) |
| T527 系列，飞凌产品介绍 | **约 36,700 DMIPS** | 板商标称的处理器指标，公开介绍未给出复现条件，不作为单核或板级实测值。[产品介绍](https://www.forlinx.com/news/1213.html) |
| STM32MP157 A/C、D/F | 双 A7 分别为 **2,470 / 3,040 DMIPS** | ST 给出的 650 / 800 MHz 档位标称值，不含另外列出的 M4，也不是单核分数。[ST 产品资料，第 20 页](https://www.st.com/content/dam/is21/pdf/MC1_07_JackyLu_STM32_Industrial_Automation._V2.0_EN_reviewed.pdf#page=20) |

两条 CoreMark 记录是各自板型的单份提交，公开资料不足以确认编译器、运行频率和散热条件一致，不能用它们推断 A7 单核的差距。CoreMark、Dhrystone 的 DMIPS、Geekbench 分数和 Sysbench 的 events/s 没有通用换算。上面引用的是公开样例和厂商指标，没有在本站自有板卡上复测。GPU、VPU、NPU 和实时协核也各自计量，不计入 Linux CPU 的跑分。

### 到自己的板上，我会这样量

先认核心与调频域，不照抄他人的 CPU 编号。若系统有 CPUFreq，`related_cpus` 列出共享一个策略的 CPU，`scaling_max_freq` 是当前设置的上限，单位是 kHz。压测时另记温度与频率，有 `cpuinfo_cur_freq` 时优先读硬件反馈。`scaling_cur_freq` 在不少驱动里只反映最近一次请求的频率。[Linux CPUFreq 文档](https://docs.kernel.org/admin-guide/pm/cpufreq.html)

```sh
lscpu -e
for policy in /sys/devices/system/cpu/cpufreq/policy*; do
    [ -d "$policy" ] || continue
    printf '\n%s\n' "$policy"
    grep -H . "$policy"/related_cpus "$policy"/scaling_governor "$policy"/scaling_max_freq
done
sysbench --version
```

例如确认 RK3588 的 CPU 0–3 是 A55、4–7 是 A76 后，可以在测试板上先各跑一颗，再比较四颗 A76 与八核。这里固定 `--cpu-max-prime` 是为了让每轮做同样的事，这组参数不保证和公开 RK1 样例相同。[Sysbench CPU 测试源码](https://github.com/akopytov/sysbench/blob/master/src/tests/cpu/sb_cpu.c)

```sh
taskset -c 0 sysbench cpu --threads=1 --time=30 --cpu-max-prime=20000 run
taskset -c 4 sysbench cpu --threads=1 --time=30 --cpu-max-prime=20000 run
taskset -c 4-7 sysbench cpu --threads=4 --time=30 --cpu-max-prime=20000 run
taskset -c 0-7 sysbench cpu --threads=8 --time=30 --cpu-max-prime=20000 run
```

每种配置预热后至少跑三次，抄中位 events/s，再用实际外壳和散热条件长跑业务，观察热稳态是否降频。HMI 记触控到画面响应的 P99，采集服务记每秒处理量和积压，控制任务记周期越限。跑分够高而业务仍超时，就用 [perf](../perf-performance-analysis/) 检查热点，或按 [周期抖动实测笔记](../periodic-jitter-measurement/) 重新定义测点。

## 2. 内存、网络与扩展

| 项目 | T527 | T153 | RK3588 | RK3506 | STM32MP157 |
|---|---|---|---|---|---|
| DDR 容量口径 | FET527N-C 配 1／2／4 GB LPDDR4 | T153MX-BCX 芯片最高 4 GB；FET153-S 配 256 MB／512 MB／1 GB | 有 32 GB 板卡配置；不是所有 RK3588 主板都配 32 GB | FET3506J-S/B-S 配 256／512 MB DDR3；不把原笔记 1 GB 当板卡配置 | 芯片外接 DDR 最高 1 GB；板卡容量另查 |
| 以太网 | 2× GMAC；实际百兆/千兆由 PHY、复用和底板决定 | T153MX-BCX 规格为 3× 千兆 GMAC，底板未必全引出 | 2× 千兆以太网控制器；板端口以实际设计为准 | FET3506J-S 提供 2× 百兆 RMII | 1× 千兆 Ethernet MAC，支持 IEEE 1588 时间戳 |
| CAN | 2× CAN；OK527N-UP4 标为经典 CAN 2.0B | T153MX-BCX：2× CAN FD | 有原生 CAN；针对具体芯片修订版、BSP 和板卡复核 FD | FET3506J-S：2× CAN FD，兼容经典 CAN | 2× FDCAN，支持 TTCAN 功能 |
| 扩展总线 | PCIe 2.1／USB 3.x 复用资源；另有 USB 2.0 | LocalBus 可对接 FPGA；USB 2.0 以板卡为准 | PCIe 3.0（最高 ×4）、SATA 3、USB 3.1 Gen 1；部分 PHY 复用，不等同于 RK3588S/S2 | DSMC/FlexBus、USB 2.0、MIPI DSI/RGB | Quad-SPI、FMC、DFSDM、USB 2.0、RGB/MIPI DSI |
| 软件入口 | 全志/板商 Linux BSP；验证显示、视频和 NPU 工具链 | Tina Linux + RTOS/裸机 AMP；可评估 PLC 和 EtherCAT 主站 | 板商 Linux/Android；验证 RKNN、MPP 和目标内核支持 | 板商 Linux BSP；如需 M0 固件，先核对 SDK | OpenSTLinux + STM32CubeMP1；主线支持进度逐外设核对 |

GMAC 是片上 MAC，RGMII/RMII 是 MAC 到 PHY 的接口。板卡规格应另写「可同时使用的端口数、PHY 型号、隔离、速率和复用条件」。4 GB 地址上限也不等于应用可用 4 GB；要扣除系统、保留区和多媒体缓冲。

## 3. 按应用选择验证对象

| 应用 | 候选 | 首轮验证 |
|---|---|---|
| 低成本小屏 HMI、简单 IO | RK3506 | 目标屏实测刷新与触控延迟；同时跑网络、日志，记录内存峰值 |
| PLC、运动协调、EtherCAT 主站 | T153；如端口和时序要求较低也可评估其他平台 | 固定从站、PDO 和周期，在 HMI 与 IO 负载下记录调度抖动、WKC 和掉线恢复 |
| 工业 HMI、轻量视觉 | T527；ST 工具链及片内协核优先时评估 STM32MP157 | 在目标屏和摄像头上跑完整链路；核对 NPU 算子、内存以及片内协核资源归属 |
| 多路视觉、较重推理、高清视频 | RK3588 | 检查模型量化、回退算子、视频 profile 和 DMA 缓冲；并发下量测延迟与功耗 |
| HMI 加本地实时控制 | STM32MP157，或 Linux 主板加独立 MCU | 分别复位 Linux 与 MCU，检查输出行为、IPC 重连、启动耗时与硬件联锁 |

选型记录至少包含 `芯片订货号、核心板与底板版本、内存/存储、内核与 DTB、BSP 来源、可并用的接口、典型及最坏负载、实测结果`。不按制程或 TOPS 单项判定整机性能，也不将芯片的安全功能视为整机已通过认证。

## 延伸阅读

[Linux 启动与驱动移植](../linux-boot-and-driver-porting/)接着讨论启动日志、设备树和外设枚举。

---

本文整理自《嵌入式 Linux 与 MCU 知识体系》专题笔记。返回[嵌入式 Linux 与 MCU 知识体系](../embedded-linux-mcu-knowledge-map/)。
