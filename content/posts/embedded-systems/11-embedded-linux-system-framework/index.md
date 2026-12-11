---
title: "嵌入式 Linux 系统框架，从上电到业务运行"
date: 2026-12-11T14:00:00+08:00
draft: false
slug: "embedded-linux-system-framework"
weight: 2
description: "沿采集网关的启动链和数据路径，理解 SoC、板级芯片、U-Boot、Linux 内核、驱动、rootfs 和业务应用的分工。"
summary: "沿采集网关的启动链和数据路径，理解 SoC、板级芯片、U-Boot、Linux 内核、驱动、rootfs 和业务应用的分工。"
categories: ["嵌入式系统", "Linux"]
tags: ["嵌入式 Linux", "系统框架", "SoC", "U-Boot", "BSP", "设备驱动"]
toc: true
---

手上有一块采集网关。板子上电后，需要读温度、收 CAN 报文、存日志，最后把数据上传。第一次接手这类项目，我会画两条路径。第一条从供电走到应用启动，第二条从传感器走到业务服务。启动日志停在哪里，以及数据在哪一段消失，对应的工程和工具往往不同。

## 整机分层与硬件组成

{{< image src="system-layers.svg" alt="嵌入式 Linux 从板级硬件、启动固件、内核到用户态及业务应用的五层框架" caption="从底往上看依赖。U-Boot 负责交接启动，业务运行期间通过 Linux 内核访问硬件。" >}}

| 层 | 工程里通常有什么 | 我会拿什么对照 |
| --- | --- | --- |
| 板级硬件 | SoC、DDR、eMMC 或 SPI Flash、PMIC、晶振、复位和调试串口，以及外设、连接器和收发器 | 原理图、芯片手册、PCB 版本、载板引脚表 |
| 启动固件 | 芯片固化的 Boot ROM、板商启动组件、U-Boot、环境变量和启动配置 | SDK 中的 loader、U-Boot 配置、分区表和串口日志 |
| Linux 内核与驱动 | 调度、虚拟内存、中断、网络、文件系统，以及 GPIO、I²C、SPI、CAN、DMA 等子系统和具体驱动 | 内核源码、Kconfig、DTS/DTB、`Image` 或对应内核镜像、模块 `.ko` |
| rootfs 与系统服务 | init、libc、共享库、工具、固件文件、账号权限、网络和日志服务 | Buildroot 配置、Yocto 镜像或板商发行版、软件包清单、服务配置 |
| 业务应用 | 采集、状态机、协议处理、告警、显示、日志、云端连接 | C/C++ 等源码、应用配置、服务单元、通信协议和回归用例 |

日常说的 **SoC** 是一颗集成 CPU 和外设控制器的主芯片。CPU 跑 Linux，片内 I²C、CAN、Ethernet MAC 等控制器负责各自的总线工作。外面的 **驱动芯片、收发器、传感器** 是板上实物。Linux 的 **设备驱动** 是控制这些硬件或将其接入内核子系统的软件。

| 板上路径 | 芯片与软件怎么配合 |
| --- | --- |
| I²C 控制器 → 温度传感器 | I²C 控制器驱动负责发起传输。温度芯片若有专用驱动，由它处理寄存器和数据格式，再按驱动设计从 `hwmon` 或 IIO 等接口提供读数 |
| CAN 控制器 → CAN 收发器 → CANH/CANL | 控制器处理帧、仲裁和错误状态。收发器负责差分信号，可能还有使能或待机脚。Linux 侧通过 SocketCAN 使用 `can0` 等接口 |
| UART → RS-485 收发器 → A/B 线 | UART 处理串口数据，收发器驱动差分线路。半双工项目还要确认方向切换由 UART/驱动还是外部电路负责 |
| PWM/GPIO → 功率驱动芯片 → 执行器 | SoC 提供逻辑控制，外部驱动芯片提供相应输出。业务指令、实时控制和硬件保护的职责由整机设计确定 |

同样叫 CAN 不通，现场可能是 `can0` 没注册、收发器没退出待机，或者总线没有对端应答。先确认问题落在哪一段，再动设备树或应用。相关接口细节见 [板级接口与工业总线](../board-interfaces-and-industrial-buses/)。

## 从上电到应用启动

{{< image src="boot-flow.svg" alt="供电和复位后，SoC Boot ROM 经早期加载器、U-Boot、Linux 内核进入用户态和业务进程" caption="典型 U-Boot 启动流程。早期固件、信任链和启动介质按 SoC 与板商 BSP 确认。" >}}

1. **供电与 Boot ROM**。电源、复位和时钟达到硬件条件后，SoC 开始执行片内 Boot ROM。Boot ROM 根据启动模式和平台规则读取启动介质。抓不到串口日志时，先确认这块板的早期阶段是否会输出日志。
2. **早期加载与 U-Boot**。板商 loader 或 U-Boot 的 SPL 等阶段可能初始化 DDR，再加载后续固件和 U-Boot proper。常规 U-Boot 启动会选择介质、分区和配置，加载内核、DTB，并按配置交付 initramfs。部分平台还有 TF-A、OP-TEE 或芯片专用启动组件，具体顺序看 BSP。[U-Boot 启动阶段](https://docs.u-boot.org/en/latest/usage/spl_boot.html)
3. **Linux 内核**。内核初始化内存管理、调度、中断、总线和驱动，根据活动 DTB 建立设备描述。需要访问实际根文件系统时，内核或 initramfs 中的早期用户态按设计找到并切换到该 rootfs。[Linux 设备树](https://docs.kernel.org/devicetree/usage-model.html) · [initramfs](https://docs.kernel.org/filesystems/ramfs-rootfs-initramfs.html)
4. **用户态与业务**。内核启动 PID 1。常见为 systemd、BusyBox init 或启动脚本。网络、设备权限、数据分区和配置准备好后，服务管理器启动守护进程或 HMI。网关需要等到采集和上传服务可用，再算业务启动完成。

| 当前最后的现象 | 先去看哪里 |
| --- | --- |
| 没有任何串口输出 | 供电、复位、串口电平/波特率和启动模式，再查板商恢复与启动介质说明 |
| 有 U-Boot 提示，内核没输出 | 当前选中的内核、加载地址、DTB、启动命令和内核串口参数 |
| 内核已跑，日志停在挂载 rootfs | `root=`、分区是否可见、存储控制器和文件系统驱动、initramfs 的挂载流程 |
| 有 shell，业务服务还没起来 | PID 1、运行依赖、服务日志、权限、配置与启动顺序 |

正常启动先保存一份完整串口日志，把 U-Boot、内核第一行、根文件系统和业务就绪标出来。故障时拿同一板型、同一启动介质的基线逐段对照。进一步排查见 [Linux 启动与驱动移植](../linux-boot-and-driver-porting/) · [BSP 启动链笔记](../embedded-linux-bsp-boot-dtb/)。

## 一路数据怎么走到业务进程

{{< image src="sensor-to-app.svg" alt="温度数据依次通过传感器、I²C 总线、SoC 控制器、Linux 控制器驱动和温度驱动，再到 hwmon 接口与采集服务" caption="以 I²C 温度采集为例。设备树提供总线、地址、型号等资源描述，运行时数据沿驱动和用户态接口传递。" >}}

举个温度数据始终为空的例子。按这条链查，常比从应用日志来回猜快。

1. **看硬件**。传感器供电是否正常，原理图上的地址脚接到哪里，SCL/SDA 是否接到这一组 I²C 控制器。用逻辑分析仪确认传输时是否有应答。
2. **看活动设备树**。板子的 DTS 通常在对应 I²C 控制器节点下描述传感器。`compatible` 匹配驱动支持的型号，`reg` 填设备地址，供电、复位和中断资源按 binding 填。定制后核对启动实际加载的 DTB，以及驱动是否被编入或正确加载。[I²C 设备实例化](https://docs.kernel.org/i2c/instantiating-devices.html)
3. **看驱动与接口**。控制器驱动建适配器，传感器驱动绑定并注册标准接口。比如温度驱动可能提供 `/sys/class/hwmon/hwmon*/temp1_input`，而常见 ADC 也可能走 IIO。设备编号可能随枚举顺序变化，应用按名称、标签或设备路径确认目标，并从相应 ABI 核对单位。[hwmon sysfs 接口](https://docs.kernel.org/hwmon/sysfs-interface.html) · [IIO 简介](https://docs.kernel.org/driver-api/iio/intro.html)
4. **看业务读取**。驱动读得到值以后，核对采集服务的路径、执行权限、采样周期、时间戳和异常处理。业务侧负责过滤、告警规则、落盘和上报，也应记录读失败和上报失败各发生了几次。

在实验板上先抄几项现场。下面的文件和工具按镜像实际支持情况选用。

```sh
uname -r
cat /proc/cmdline
tr '\0' '\n' < /proc/device-tree/model
ls /sys/bus/i2c/devices/
ls /sys/class/hwmon/
dmesg | tail -n 80
```

如果温度设备已绑定、sysfs 有值，应用却一直报打开失败，我会先查它的服务账号、配置和实际打开的路径。如果内核日志报 probe 失败，就回到设备树和硬件链。从 CAN、摄像头或 PWM 方向查也是同一个办法，只是接口和观测工具换掉。

## 接手的任务不同，从不同位置改

| 项目起点 | 主要工作 | 第一份验收结果 |
| --- | --- | --- |
| **现成开发板，写业务** | 用原厂镜像和 SDK，做应用交叉编译、部署、服务管理和网络通信 | 最小程序能跑，业务服务能重启，真实数据能走一遍 |
| **同 SoC 换自研底板** | 过电源、时钟、复位和引脚。适配 DTB、pinmux、GPIO、PHY、面板和启动介质等板级资源 | 留一份可启动的串口日志。存储、网口和关键外设逐项验证 |
| **新 SoC、新 DDR 或新存储** | 先求可恢复启动，再跟 SoC 厂商 BSP 处理早期固件、DDR、U-Boot、内核和工具链 | 启动和恢复路径都能复现。随后再进内核驱动和用户态 |
| **更换外设驱动芯片** | 原理图上逐段比总线、电平、供电和时序。先核对现有驱动支持，再改 DTS、驱动或板级资源 | 总线有正确应答，内核完成绑定，标准接口读写符合预期 |
| **Linux 加实时核** | Linux 管界面、网络和文件。MCU/实时核管有明确期限的采样与执行。按 BSP 选 CAN、UART 或片内 IPC | 检查消息超时、两侧独立重启和恢复，并用仪器量关键周期或响应延迟 |

例如在支持异构处理的 T153 或 RK3506 板卡上，可以按板商 SDK 分别构建 Linux 应用和实时核固件，再接通信通道。使用 `remoteproc` / `rpmsg` 时，要有双方匹配的固件、设备树和消息约定。项目依赖实时核时，把它的加载顺序和故障恢复一起归档。[Linux rpmsg](https://docs.kernel.org/staging/rpmsg.html) · [双核联调笔记](../linux-mcu-amp-toolchains/)

## 跨层交付时留一套能复现的版本

板卡层留硬件版本和原理图。BSP 层留 bootloader、内核配置、DTB、模块和分区布局。系统层留镜像配置、工具链及 sysroot。业务层留可执行文件、配置和所依赖的系统接口。给设备分开的升级包要注明兼容组合，复测时用同一套工件和同一份业务负载。[系统方案选型](../embedded-linux-build-overview/) · [交叉工具链与 ABI](../embedded-cross-toolchain-abi/)

我会再记三项时间：启动到内核、启动到业务就绪、输入到业务输出。前两项比较开机路径，第三项查业务时延。需要验证控制周期时，仪器上的同一对测点也应随版本保留。[周期抖动实测笔记](../periodic-jitter-measurement/)
