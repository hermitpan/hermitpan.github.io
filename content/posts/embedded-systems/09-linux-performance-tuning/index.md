---
title: "Linux 高性能调优总览"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "linux-performance-tuning"
weight: 10
description: "从硬件、CPU、内存、存储、网络和实时性入手，结合观测与回滚建立调优流程。"
summary: "从硬件、CPU、内存、存储、网络和实时性入手，结合观测与回滚建立调优流程。"
tags: ["性能调优","实时 Linux","cgroup","尾延迟"]
categories: ["嵌入式系统","Linux"]
toc: true
---

适用于 Linux 服务器、网关、代理、HMI、边缘计算及工业通信。先用业务指标定义目标，再采集基线、重现瓶颈、单项调整和复测。记录内核与 BSP、设备树、驱动和固件、容器限额、负载配比、环境温度及观测时长。前后对照应采用相同的请求速率、并发、报文或 IO 大小和冷热条件。延迟统计同时记录样本量、超时与失败数，避免漏掉负载发生器因服务卡顿而未按计划发出的请求。

| 目标 | 验收指标 | 优先验证的方向 |
|---|---|---|
| 吞吐优先 | 在错误率与尾延迟达标时，持续完成的请求数、包速率、带宽或 IOPS | 多核并行、批处理、NUMA 本地化、多队列、合适的缓冲和预读 |
| 低延迟或实时优先 | 端到端 P99/P99.9、观测到的最大延迟、周期抖动及截止期违约次数 | 缩短排队、减少共享资源争用、隔离 CPU 与 IRQ、约束回写与内存分配 |
| 嵌入式长稳 | 热稳态下的吞吐和延迟、温度、频率、功耗及错误计数 | 先查散热、供电、DDR 带宽和 eMMC 持续写入能力，再调整软件 |

## 一、硬件与 BIOS / 固件

- **C-states 与 P-states。** C-states 影响空闲唤醒延迟，P-states 影响运行时性能和功耗。测到唤醒尖峰时可限制深度 C-states，并在长时间负载下复测功耗、温度和降频。固件有 `Performance` 配置时，记录开启前后的实际频率和尾延迟。
- **SMT / HT 与 NUMA。** 通常先保留 SMT 测吞吐。如果同一物理核的线程因共享缓存或执行资源争抢而抬高尾延迟，先换绑核布局，再评估关闭 SMT。多路机器用 `lscpu`、`numactl --hardware` 和设备的 `numa_node` 确认拓扑，让业务线程、内存与网卡或 SSD 尽量处于同一 NUMA 节点。
- **PCIe 与虚拟化。** 用 `lspci -vv` 核对网卡或 NVMe 实际协商的速率与宽度。测到 PCIe 唤醒延迟时可评估 ASPM 配置并记录功耗变化。SR-IOV 按设备直通、隔离和运维需求取舍。云实例还要观察 CPU `%steal`、CPU 配额与云盘限速。
- **ARM 板卡。** 从 BSP、设备树 OPP、散热与电源预算入手。异构核心按实测分配线程，比较低温与热稳态表现。若 BSP 通过 `/sys/class/devfreq/` 提供 DDR、GPU 或 NPU 的调频信息，同时记录设备频率。更换固件或 DTB 时记录对应版本。[CPUIdle](https://docs.kernel.org/admin-guide/pm/cpuidle.html) · [CPUFreq](https://docs.kernel.org/admin-guide/pm/cpufreq.html) · [Devfreq](https://docs.kernel.org/driver-api/devfreq.html)

## 二、CPU、调频与调度

- **检查 CPUFreq 驱动和策略。** 在 `/sys/devices/system/cpu/cpufreq/policy*/` 检查 `scaling_driver`、`scaling_governor`、`scaling_available_governors` 和频率上下限。常见驱动有 `intel_pstate`、`amd-pstate`、`acpi-cpufreq`，ARM 取决于 SoC 和 BSP。`performance` 偏向高性能，实际频率由驱动、硬件功耗和温控共同决定。`schedutil` 依调度器的负载信号选频，`ondemand` 是否可用取决于内核。[CPUFreq](https://docs.kernel.org/admin-guide/pm/cpufreq.html) · [intel_pstate](https://docs.kernel.org/admin-guide/pm/intel_pstate.html) · [amd-pstate](https://docs.kernel.org/admin-guide/pm/amd-pstate.html)
- **普通调度。** 老内核及部分 BSP 使用 CFS，Linux 主线从 6.6 开始向 EEVDF 演进。先用 `pidstat -t -u -w` 看线程负载和上下文切换，再用 `perf sched record -- sleep 5` 在问题复现期间短时采集，最后用 `perf sched timehist` 区分运行时间与就绪后的排队时间。旧资料中的 `kernel.sched_*` 粒度参数是否存在或生效取决于版本及配置。[EEVDF](https://docs.kernel.org/scheduler/sched-eevdf.html) · [perf sched](https://man7.org/linux/man-pages/man1/perf-sched.1.html)
- **亲和性与实时类。** 用 `taskset` 或 `sched_setaffinity()` 控制关键线程的 CPU 亲和性，绑核后检查单核负载。`chrt` 可查看或设置 `SCHED_FIFO`、`SCHED_RR` 等实时策略。为设备服务保留 CPU 时间，并核对实时优先级、权限和运行预算。高优先级 `SCHED_FIFO` 线程若一直可运行，可能饿死同核上的其他工作。[PREEMPT_RT 调度原理](https://docs.kernel.org/core-api/real-time/theory.html)
- **IRQ 与缓存。** 用 `/proc/interrupts` 的增量找热点，再核对 `/proc/irq/<IRQ>/smp_affinity_list` 与 `effective_affinity_list`。确认驱动、托管 IRQ 与 `irqbalance` 对实际分布的影响。高吞吐网卡可配合 RSS 队列分散负载，低延迟业务可实测关键 IRQ 与应用同核、同节点分核的差异。若硬件支持 CAT 等缓存分区，先用计数器和实测确认共享缓存竞争。[IRQ 亲和性](https://docs.kernel.org/core-api/irq/irq-affinity.html)

## 三、内存、NUMA 与回写

| 方向 | 关键参数与验收方式 |
|---|---|
| 交换与回收 | `vm.swappiness` 表达交换与文件页回收的相对代价。调小后看 `vmstat` 的 `si/so`、主缺页、内存 PSI 和 OOM。设为 `0` 时在特定压力下仍可能交换。使用 zram 的板卡应按 CPU 开销、回收与延迟实测。 |
| 脏页回写 | `vm.dirty_background_ratio` 或 `vm.dirty_background_bytes` 控制后台回写起点，`vm.dirty_ratio` 或 `vm.dirty_bytes` 影响写入者开始参与回写的阈值。每对选择一种表达。写入突发与 `Dirty`、`Writeback` 同步时，评估降低阈值能否收敛尾延迟，并复测持续写入带宽。 |
| 超提交与水位 | `vm.overcommit_memory` 的 `0/1/2` 分别是启发式、允许超提交和按提交上限限制。选 `2` 时核对 `CommitLimit`、`Committed_AS` 与应用的内存预留方式。`vm.min_free_kbytes` 影响分区空闲页水位，设得过高会减少可用内存并可能提前触发 OOM。 |
| 大页 | `vm.nr_hugepages` 管理显式 HugeTLB 池。THP 用 `/sys/kernel/mm/transparent_hugepage/enabled` 检查 `always`、`madvise`、`never`，并检查 `defrag` 策略。若缺页或内存整理与尖峰相关，比较 `madvise` 与当前策略，同时记录 TLB 开销、常驻内存和吞吐。 |
| NUMA 本地化 | 用 `numastat -p <PID>` 观察目标进程，用 `numactl` 配置 CPU 与内存策略。运行中改变亲和性后要复核既有页的位置。严格绑内存前先确认本地节点容量，避免局部耗尽。 |
| OOM 边界 | `oom_score_adj` 调整进程被选中的倾向，容器或服务使用 cgroup 内存边界。结合 `memory.events`、内核日志和服务重启记录，区分 cgroup OOM 与整机压力。 |

[VM 参数](https://docs.kernel.org/admin-guide/sysctl/vm.html) · [THP](https://docs.kernel.org/admin-guide/mm/transhuge.html) · [NUMA 内存策略](https://docs.kernel.org/admin-guide/mm/numa_memory_policy.html)

## 四、存储 IO 与文件系统

1. **按负载选型。** 对比 ext4、XFS 时，按实际的顺序或随机请求、文件尺寸、并发、`fsync` 频率和掉电恢复要求测试。需要整卷快照时可评估 LVM 或存储层。高频小写入的 eMMC 设备还应测剩余容量充足和接近写满时的稳态表现。
2. **保留数据落盘语义。** 业务允许省略访问时间更新时可试 `noatime`。比较在线 `discard` 与定期 TRIM 前，先确认设备和文件系统支持。保留生产数据的日志与写屏障。调低应用日志量、分盘或批量持久化前，明确可接受的数据丢失窗口。[ext4 挂载选项](https://docs.kernel.org/admin-guide/ext4.html) · [XFS 设计文档](https://docs.kernel.org/filesystems/xfs/index.html)
3. **对照调度器和预读。** 查看 `/sys/block/<dev>/queue/scheduler` 中设备提供的选项和当前策略。NVMe 或 SSD 可比较 `none` 与 `mq-deadline`，混合机械盘或有交互公平性要求的场景可测试 `mq-deadline` 或 `bfq`。顺序读评估预读增益，随机读观察额外 IO。`read_ahead_kb` 单位为 KiB，`blockdev --setra` 按 512 字节扇区计量。
4. **测应用深度和设备排队。** 分别记录应用 `iodepth`、块层 `nr_requests` 和驱动提供的硬件队列能力。`nr_requests` 影响块层可分配的请求数，设备实际的在途请求数还受硬件队列、调度器和驱动影响。逐级加并发，找出吞吐趋于平稳而 P99 开始恶化的位置。用 `fio` 测试时指定专用测试文件或测试卷，并与业务复测对照。[块设备 sysfs](https://docs.kernel.org/admin-guide/abi-stable.html#abi-sys-block-disk-queue-nr-requests) · [fio](https://fio.readthedocs.io/en/latest/fio_doc.html)
5. **按访问模式选 IO 接口。** 缓冲 IO 可利用 page cache。自行管理缓存的数据库可评估 `O_DIRECT`，检查缓冲区、偏移和长度的对齐要求，并按持久性要求执行 `fsync` 等操作。`io_uring` 可批量提交和获取异步完成事件，实测 CPU 开销、队列深度、尾延迟以及部署环境对接口的支持。[open(2)](https://man7.org/linux/man-pages/man2/open.2.html) · [io_uring_setup(2)](https://man7.org/linux/man-pages/man2/io_uring_setup.2.html)

## 五、网络与高并发连接

| 症状或目标 | 先看什么 | 确认瓶颈后再试 |
|---|---|---|
| 入站突发、连接超时 | `ss -lnt` 的监听 `Recv-Q/Send-Q`，以及两次 `nstat -asz` 采集所得的 `TcpExtListenOverflows`、`TcpExtListenDrops` 和 `TcpExtSyncookiesSent` 增量 | 排查应用 `accept()` 速度与 `listen()` backlog。`net.core.somaxconn` 限制已完成握手、等待 `accept()` 的队列上限，`net.ipv4.tcp_max_syn_backlog` 针对未完成握手的队列。启用 SYN cookies 时，SYN 队列溢出可触发回退机制，正常业务容量仍由握手和接收能力决定。 |
| 代理出站端口耗尽 | 应用是否报 `EADDRNOTAVAIL`，`ss -s` 的连接状态、连接池命中率、上游目标和 NAT 端口容量 | 优先复用上游连接，再评估扩大 `net.ipv4.ip_local_port_range`，同时核对 `ip_local_reserved_ports`。只有确认协议、内核版本和拓扑适用时才单独评估 `tcp_tw_reuse`。 |
| 长 RTT 链路吞吐不足 | `ss -ti` 的 RTT、重传、拥塞窗口与交付速率 | 以 `BDP = 带宽（bit/s）× RTT（s）÷ 8` 估算在途字节，例如 1 Gbit/s、40 ms 约 5 MB。核对 `tcp_rmem/tcp_wmem` 自动调节及 `rmem_max/wmem_max` 对应用 socket 设置的影响，按连接数估算内存用量。按实链路对比 CUBIC 和可用的 BBR，同时测丢包、时延和流间公平性。 |
| 单核软中断高、网卡丢包 | `ethtool -l`、`ethtool -S`、`/proc/interrupts` 和 `/proc/softirqs` | 先做 RSS 硬件接收分流。按驱动和流量评估 RPS/RFS 的软件接收分流、XPS 的发送队列映射，以及队列与 IRQ 亲和。对照网卡 ring、队列数和中断合并设置，观察包速率与尾延迟。 |
| 满载下排队时延上升 | `tc -s qdisc` 的 backlog、drop、overlimit，加上端到端 RTT | 找到实际瓶颈出口后测试 `fq` 或 `fq_codel`，必要时配合流量整形。增大队列有助于吸收突发，持续积压会推高尾延迟。 |

TSO/GSO/GRO 和校验和卸载可降低 CPU 开销。调整前后应同时核对抓包位置、包速率和延迟分布。巨帧只在整条路径支持目标 MTU 时启用。测得协议栈是瓶颈后，可评估用于提前处理报文的 XDP、接入用户态的 AF_XDP 或采用用户态轮询的 DPDK，并计入驱动支持、专用核心、观测和运维成本。TCP SACK 和时间戳以目标机默认值建立基线，结合重传情况和延迟分布评估。

[IP sysctl](https://docs.kernel.org/networking/ip-sysctl.html) · [Linux 网络扩展](https://docs.kernel.org/networking/scaling.html) · [AF_XDP](https://docs.kernel.org/networking/af_xdp.html) · [DPDK 轮询驱动](https://doc.dpdk.org/guides/prog_guide/ethdev/ethdev.html)

## 六、CPU 隔离、时钟与实时内核

1. **预留系统维护核。** 在目标 BSP 支持时用 cgroup v2 的 `cpuset.cpus.partition` 设置 `isolated` 来划分调度域。已有 `isolcpus=` 的设备需核对 `domain`、`nohz` 和 `managed_irq` 的作用。确定关键线程、普通线程、IRQ、workqueue 与 RCU 回调各在哪些 CPU 上运行，给系统和设备服务保留可用核心。
2. **按条件减少周期 tick。** `NO_HZ_IDLE` 针对空闲 CPU。配置 `CONFIG_NO_HZ_FULL` 后，`nohz_full=<CPU列表>` 可在指定核仅有一个符合条件的用户态任务运行时尽量停掉周期 tick，并卸载这些核的 RCU 回调。`rcu_nocbs=<CPU列表>` 可单独用于卸载 RCU 回调。实测 IRQ、内核线程或系统调用造成的抖动。
3. **确定时钟与抢占模型。** 读 `/sys/devices/system/clocksource/clocksource0/current_clocksource` 和同目录的 `available_clocksource`。稳定的 x86 TSC 或 ARM 架构定时器按平台取证，不同设备比较时间戳时应统一时基。核对 BSP 是否启用 `CONFIG_PREEMPT_RT`，验证线程化中断、IRQ 线程与应用优先级、优先级继承及仍不可抢占的路径。
4. **用业务截止期验收。** `cyclictest` 测周期线程唤醒延迟，`rtla timerlat` 可区分定时器 IRQ 与线程唤醒延迟。将结果与真实控制任务的 IO、计算及输出时间对齐，并在显示刷新、日志刷盘、网络突发和热稳态下重复采样。硬实时闭环和独立保护按项目要求分配给实时协核、MCU 或硬件保护链。[04 MCU 固件与实时控制](../mcu-firmware-real-time-control/) · [06 系统联调与项目案例](../embedded-system-integration/)

[NO_HZ](https://docs.kernel.org/timers/no_hz.html) · [内核启动参数](https://docs.kernel.org/admin-guide/kernel-parameters.html) · [PREEMPT_RT 原理](https://docs.kernel.org/core-api/real-time/theory.html) · [rtla timerlat](https://docs.kernel.org/tools/rtla/rtla-timerlat.html)

## 七、应用、进程与线程

- **按阶段计时。** 记录入口排队、调度唤醒、锁等待、业务执行、下游调用和发送完成。计算型请求用 `perf top`、`perf record` 找 CPU 热点。CPU 利用率低而请求慢时，追踪锁、IO 或下游等待。
- **控制并行和排队。** 依据 CPU 核数与阻塞特征配置线程池，限制队列并做背压。大量连接可用 `epoll` 或异步模型减少线程切换。批处理改善吞吐时，给凑批时间设置上限。用 CPU 采样和锁等待定位热点，再选细粒度锁、分片或无锁结构。
- **减少周期线程的波动。** 在初始化阶段预分配并触碰关键缓冲区，按权限和内存预算评估 `mlockall()`。周期任务可用单调时钟的绝对时间定时，减少累计漂移，并记录超期。合并可延后的定时器，将持久化与日志移出关键路径。
- **核对进程资源。** 检查 `/proc/<PID>/limits` 中的打开文件、进程数和锁定内存上限，核对 `ulimit` 与服务管理器实际传递的限制。若分析确认分配器锁竞争，再比较 glibc、jemalloc 或 tcmalloc 的 CPU、常驻内存和延迟。

## 八、cgroup 与容器隔离

| 资源 | cgroup v2 接口 | 验证信号 |
|---|---|---|
| CPU | `cpu.weight` 分配竞争时的相对份额，`cpu.max` 限制周期内可用 CPU 时间。`cpuset.cpus` 和 `cpuset.mems` 限定 CPU 与内存节点。 | `cpu.stat` 中 `nr_throttled`、`throttled_usec` 的增量，`cpuset.cpus.effective` 与业务尾延迟 |
| 内存 | `memory.low` 提供尽力保护，`memory.high` 触发限速和回收，`memory.max` 是硬上限。 | `memory.current`、`memory.events`、`memory.pressure` 以及应用重启 |
| IO | 按块设备评估 `io.weight` 的比例分配、`io.max` 的读写带宽或 IOPS 限制，并核对控制器与设备栈支持。 | `io.stat`、`io.pressure` 以及业务 IO 时延 |

先用 `/proc/<PID>/cgroup` 找到目标进程的层级，并检查父级限额和有效值。旧 BSP 可能用 cgroup v1 或混合挂载，接口以实机为准。隔离后让两个负载同时运行，确认后台压力下核心服务仍达标。[cgroup v2](https://docs.kernel.org/admin-guide/cgroup-v2.html) · [cgroup v1](https://docs.kernel.org/admin-guide/cgroup-v1/index.html)

## 九、安全、审计与日志

- **保留安全基线。** 先量化审计、日志、加密或包过滤的成本，保留必要的审计覆盖和 CPU 漏洞缓解。将高频重复日志限速，按持久化要求采用有界队列、异步写入和批量刷盘。明确队列满时的告警、丢弃范围和优先级。
- **优化数据路径。** 防火墙可评估用 nftables `set` 或 `map` 合并大量同类匹配，保留策略语义并核对规则计数、业务结果与丢包。`tcpdump`、`bpftrace`、`bcc` 和 block tracing 按接口、进程和时间窗口缩小采样范围，核对采集开销与异常发生时序。[nftables 手册](https://www.netfilter.org/projects/nftables/manpage.html)

## 十、观测、压测与回滚

### 从现象缩到瓶颈

以下只读采集命令在目标 Linux 运行。精简 BSP 可按安装情况以 `/proc`、`/sys` 补充采集，PSI 接口取决于内核配置。

```sh
uname -r
cat /proc/cmdline
cat /proc/pressure/cpu /proc/pressure/memory /proc/pressure/io
mpstat -P ALL 1 5
pidstat -u -r -d -w 1 5
vmstat 1 5
iostat -xz -y 1 5
ss -s
ss -lnt
nstat -asz
```

| 先用 `top`、`htop` 或 `sar` 发现 | 下一步与证据 |
|---|---|
| 单核或单线程跑满 | `mpstat` 与 `pidstat` 找核和线程，再用 `perf top` 或短时 `perf record` 找函数。若整机仍空闲，同时查配额节流和线程亲和性。 |
| 尾延迟飙升且频繁换入换出 | 对齐 `vmstat`、`/proc/meminfo`、`numastat`、内存 PSI 与 cgroup 事件，区分交换、回收、NUMA 远程访问和单个服务超限。 |
| 吞吐平稳但写延迟突然增大 | 对照 `iostat` 的 `await`、`aqu-sz`、IO PSI 和应用 `fsync`，需要时用 `blktrace` 或 eBPF 找等待阶段。并行 SSD 或 RAID 需结合队列、延迟与吞吐判断饱和度。 |
| 代理超时或网关丢包 | 对齐 `ss`、`nstat`、`ethtool`、`tc` 与应用日志的时间和计数，使用短时 `tcpdump` 验证握手、重传或链路时序。 |
| 周期线程偶发超期 | 对齐 `cyclictest` 或 `rtla timerlat` 的样本、IRQ 分布、回写、温度和业务测点，区分唤醒迟、计算慢和输出链路阻塞。 |

[PSI](https://docs.kernel.org/accounting/psi.html) · [sysstat 工具](https://github.com/sysstat/sysstat) · [iostat 指标说明](https://github.com/sysstat/sysstat/blob/master/man/iostat.in)

### 两组 sysctl 试验模板

以下数值供测试环境试验。先用 `sysctl <键名>` 记录实机原值，再用 `sudo sysctl -w 键名=值` 逐项试验，按同一负载对比基线。

**高并发网络版**适用于短连接突发已导致监听排队或 SYN 队列溢出的测试。前一项配合应用 backlog 验证，后一项在握手队列成为限制时单独验证。跟踪连接成功率、`ListenOverflows`、SYN cookies、连接建立 P99 和 socket 内存。

```ini
net.core.somaxconn = 8192
net.ipv4.tcp_max_syn_backlog = 8192
```

**低延迟实时版**适用于日志或文件写入与周期抖动同时出现的测试。此处用 8 MiB 后台阈值、32 MiB 写入者阈值做对照，按内存容量、写入速率及设备稳态能力调整。对照 `Dirty`、`Writeback`、IO PSI、写入吞吐与周期超期次数。

```ini
vm.dirty_background_bytes = 8388608
vm.dirty_bytes = 33554432
```

按「原值 → 调整值 → 原值」复测关键指标，确认收益能随参数改变复现。脏页参数按原来生效的 `bytes` 或 `ratio` 形式恢复。测试通过后再将单项有效设置纳入目标发行版的 sysctl 配置，在使用 `sysctl.d` 的系统上可保存到 `/etc/sysctl.d/`，并在重启后复查实际生效值。引导参数、cgroup 限额和应用配置在各自的管理入口持久化及回退。[IP sysctl](https://docs.kernel.org/networking/ip-sysctl.html) · [VM sysctl](https://docs.kernel.org/admin-guide/sysctl/vm.html)

### 嵌入式验收示例

以周期为 **1 ms** 的 EtherCAT 主站为例。分别测量计划时刻到线程唤醒、唤醒到主站实际发帧、发帧到从站接收、接收到物理输出这四段延迟，配合工作计数器（WKC）、分布式时钟（DC）偏差和应用超期计数判断哪一段先异常。跨设备时间戳使用同步时钟，或用同一仪器对齐主从测点。对照空载、典型工况和 HMI 刷新、网络突发、eMMC 写日志同时发生的热稳态工况。记录每组的样本数、P99.9、最大观测值、违约次数、试验时长与版本。允许的抖动和超时阈值由项目规格给出。[02 启动与驱动移植](../linux-boot-and-driver-porting/) · [06 系统联调与项目案例](../embedded-system-integration/)

---

本文整理自《嵌入式 Linux 与 MCU 知识体系》专题笔记。返回[嵌入式 Linux 与 MCU 知识体系](../embedded-linux-mcu-knowledge-map/)。
