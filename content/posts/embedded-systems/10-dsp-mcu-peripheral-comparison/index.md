---
title: "DSP 与 MCU 外设能力总表"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "dsp-mcu-peripheral-comparison"
weight: 11
description: "按采样、定时、通信与调试能力对比代表器件，说明封装引脚、板级设计与原型验证。"
summary: "按采样、定时、通信与调试能力对比代表器件，说明封装引脚、板级设计与原型验证。"
tags: ["DSP","MCU","外设选型","EtherCAT"]
categories: ["嵌入式系统","MCU","通信"]
toc: true
---

[03 MCU 芯片规格与选型](../mcu-chip-selection/) · [05 板级接口与工业总线](../board-interfaces-and-industrial-buses/)

沿用专题 03 的六款芯片，加入实时控制 DSP/MCU **TI TMS320F28388D**、定点和浮点信号处理 DSP **TI TMS320C6748**，以及有线联网 MCU **STM32H743ZI**。Linux 主板的网口与扩展总线见 [01 Linux 主板规格与选型](../embedded-linux-board-selection/)。

## 1. 外设能力总表

表内数量按芯片型号统计，`—` 表示缺少对应的片上功能。STM32F103C8、STM32G474RE 和 STM32H743ZI 分别按 LQFP48、LQFP64 和 LQFP144 核对。设计时同时检查片上实例数、引脚复用和底板端口数。

| 外设 / 能力 | HPM6E80 | ESP32-C3 | ESP32-C6 | ESP32-S3 | STM32F103C8 | STM32G474RE | STM32H743ZI | TI TMS320F28388D | TI TMS320C6748 |
|---|---|---|---|---|---|---|---|---|---|
| **10 Mb/s 有线以太网** | ENET MAC + 外置 PHY | — | — | — | — | — | MAC + 外置 PHY | CM EMAC + 外置 PHY | EMAC + 外置 PHY |
| **100 Mb/s 有线以太网** | ENET 可用 MII/RMII/RGMII，配外置 PHY | — | — | — | — | — | 1× MAC，MII/RMII | 1× CM EMAC，MII/RMII，支持 IEEE 1588 | 1× EMAC，MII/RMII |
| **1000 Mb/s 有线以太网** | 1× 千兆 ENET，走 RGMII + 外置千兆 PHY | — | — | — | — | — | — | — | — |
| **EtherCAT / TSN** | 1× EtherCAT 从站控制器（ESC），支持最多 3 端口。另有 3 外部 + 1 内部端口的 100/1000 Mb/s TSN 交换机 | — | — | — | — | — | — | 1× EtherCAT ESC，核对 PHY、时钟与引脚 | — |
| **经典 CAN** | 8× CAN FD 控制器可配置经典模式 | 1× TWAI | 2× TWAI | 1× TWAI | 1× bxCAN | 3× FDCAN 支持经典模式 | 2× FDCAN 支持经典模式 | 2× DCAN + 1× MCAN 可用经典模式 | — |
| **CAN FD** | 8×，手册标称数据段最高 8 Mb/s | — | — | — | — | 3× FDCAN | 2× FDCAN | 1× MCAN，可分配给 C28x CPU1 或 CM | — |
| **通用 SPI** | 8× | 1× SPI2 | 1× 通用 SPI | 2× SPI2/3 | 2× | 3×（SPI1–3） | 6× | 4×，手册标称最高 50 MHz | 2× |
| **串行存储接口** | XPI，外接串行 Flash/PSRAM，支持多线模式 | SPI0/1 供 Flash 存储访问 | SPI0/1 供 Flash 存储访问 | SPI0/1 供 Flash/PSRAM，支持 Quad/Octal，查模组料号 | 可用通用 SPI 接串行 Flash | 1× Quad-SPI | 1× Quad-SPI | 可用通用 SPI 接串行 Flash | 可用通用 SPI 接串行 Flash |
| **串口 USART / UART / SCI** | 17× UART（含 1× PUART） | 2× UART | 2× UART + 1× LP UART | 3× UART | 3× USART | 3× USART + 2× UART + 1× LPUART | 4× USART + 4× UART + 1× LPUART | 4× C28x SCI + 1× CM UART | 3× UART |
| **RS-485（常用两线半双工）** | UART + 外置 485 收发器，规划方向控制引脚 | UART + 外置 485 收发器，可用 ESP-IDF 半双工模式 | 同 C3 | 同 C3 | USART + 外置 485 收发器，GPIO 控制 DE | USART/UART + 外置 485 收发器，可选支持硬件 DE 的端口 | USART/UART + 外置 485 收发器，可选支持硬件 DE 的端口 | SCI/UART + 外置 485 收发器，规划 GPIO 控制 DE | UART + 外置 485 收发器，规划 GPIO 控制 DE |
| **RS-422（常用四线全双工）** | UART + 外置 422 驱动器/接收器 | 同 HPM6E80 | 同 HPM6E80 | 同 HPM6E80 | USART + 外置 422 驱动器/接收器 | 同 F103C8 | 同 F103C8 | SCI/UART + 外置 422 驱动器/接收器 | UART + 外置 422 驱动器/接收器 |
| **I²C / IIC** | 8×，支持 100/400 kbit/s 和 1 Mbit/s | 1× | 1× 主域 + 1× LP I²C | 2× 通用 I²C | 2× | 4× | 4× | 2× C28x I²C + 1× CM I²C | 2× |
| **PWM / 控制定时器** | 4× PWMV2，最多 32 路输出，100 ps 级边沿步进，支持互补、死区、故障保护 | LEDC，最多 6 路 | LEDC 最多 6 路 + 1× MCPWM | LEDC 最多 8 路 + 2× MCPWM | TIM1 支持互补 PWM、死区和刹车。另有 TIM2/3/4 | HRTIM 标称 184 ps，另有高级定时器和通用定时器 | HRTIM 标称 2.1 ns，另有 TIM1/TIM8 等 | 16× ePWM 模块，共 32 路输出，其中 16 路支持高分辨率。支持 Trip Zone | 2× eHRPWM，合计最多 4 路单边沿或双边沿对称 PWM，或 2 路双边沿非对称 PWM |
| **片上 ADC** | 4×，每模块标称 16 位/2 MSPS，或 12 位/4 MSPS | 2× 12 位 SAR，硬件规格合计 6 路，ESP-IDF 正常采样用 ADC1 | 1× 12 位 SAR，最多 7 路 | 2× 12 位 SAR，硬件规格合计 20 路，连续采样用 ADC1，ADC2 单次采样需考虑 Wi-Fi 共用 | 2× 12 位，LQFP48 有 10 个外部模拟输入 | 5× 12 位，标称最高 5 MSPS，支持硬件过采样 | 3× SAR，支持最高 16 位模式 | 4×，每模块标称 12 位单端/3.5 MSPS，或 16 位单端/差分 1.1 MSPS | —，可外扩 SPI ADC 或按时序匹配并行 ADC |
| **DAC / 模拟输出** | 比较器内有 8 位阈值 DAC。通用模拟输出需外置 DAC | — | — | — | — | 7 个 12 位 DAC 通道，其中 3 个可外引、4 个用于内部连接 | 2 个 12 位 DAC 输出通道 | 3× 12 位缓冲型 DAC 输出。CMPSS 内部阈值 DAC 另计 | —，可外接 SPI DAC 或串行音频编解码器 |
| **比较器 / 运放 / 快速保护** | 8× 比较器，可配合 PWM 故障保护 | 依赖板级模拟保护 | 依赖板级模拟保护 | 依赖板级模拟保护 | TIM1 的 BKIN 可接外部保护信号 | 7× 比较器、6× 运放，可与定时器/HRTIM 配置硬件保护 | 2× 比较器、2× 运放，可用定时器刹车/故障输入实现保护 | 8× CMPSS，可经 X-BAR/Trip Zone 关断 PWM | 可配板级保护 |
| **编码器 / 捕获 / ΣΔ** | QEI/QEO/SEI、旋变解码器、SDM（8 路） | GPIO 和定时器可测简单脉冲 | PCNT、MCPWM 捕获 | PCNT、MCPWM 捕获 | 定时器支持编码器模式和输入捕获，按引脚分配 | 定时器编码器/捕获，可配合 CORDIC、FMAC | 定时器编码器/捕获，另有 DFSDM | 3× eQEP、7× eCAP、8 路 SDFM 输入，另有 CLA | 3× eCAP，可做捕获或辅助 PWM |
| **EMIF 类并行扩展** | FEMC 支持 SDRAM/异步 SRAM 类存储，SDRAM 支持 8/16/32 位。另有 PPI 可接 FPGA 等 | — | — | —，LCD_CAM 可接匹配时序的并行数据流 | — | RE/LQFP64 无 FSMC 引出 | FMC，可接 SDRAM、异步 SRAM、NOR/NAND 等，核对位宽和封装 | 支持异步存储器和 SDRAM。EMIF1 支持 16/32 位配置，16 位 EMIF2 仅 337 球 ZWT 封装引出 | EMIFA 支持 8/16 位异步存储及 16 位 SDRAM。另有独立 16 位 DDR2/mDDR 控制器和 uPP |
| **DMA** | HDMA、XDMA、DMAMUX | GDMA | GDMA | GDMA | DMA1，7 通道 | DMA1/2 + DMAMUX | DMA1/2、BDMA、MDMA，另有以太网 DMA | 两个 6 通道 C28x DMA，CM 侧另有 µDMA 和以太网 DMA | EDMA3，可配合 McASP、McBSP、SPI 等持续搬运 |
| **常用数字扩展** | USB 2.0 HS OTG（片上 PHY）、2× I²S、PDM | USB Serial/JTAG、I²S | USB Serial/JTAG、I²S、SDIO 从机 | USB OTG FS、USB Serial/JTAG、I²S、LCD_CAM、SD/MMC | USB FS Device | USB FS Device、UCPD | USB OTG FS/HS（核对 HS 所需 PHY）、SAI/I²S、SDMMC、DCMI | USB 2.0、2× McBSP、CLB | 1× McASP、2× McBSP、16 位 HPI、USB、MMC/SD、SATA |
| **调试接口与探针** | RISC-V JTAG，HPM6E00EVK 板载 FT2232 可配 OpenOCD。J-Link 支持 HPM6E80xVMx 和 HPM6E80xGNx | USB Serial/JTAG + OpenOCD。外接 J-Link 需确认 GPIO JTAG 路由与 eFuse | USB Serial/JTAG + OpenOCD。外接 J-Link 需确认 GPIO JTAG 路由与 eFuse | USB Serial/JTAG + OpenOCD。外接探针需确认 GPIO JTAG 路由及芯片支持 | SWD/JTAG，可用 ST-LINK 或 J-Link | SWD/JTAG，可用 ST-LINK 或 J-Link | SWD/JTAG，可用 ST-LINK 或 J-Link | TI JTAG + CCS/XDS，官方 controlCARD 板载隔离 XDS100v2 | TI JTAG + CCS/XDS，按板卡排针、目标电压选探针 |

## 2. 板级设计与验收

| 检查项 | 原理图、固件和验收重点 |
|---|---|
| **10M / 100M / 1000M** | 上表单位为 Mb/s，三档可由同一个支持多速率的 MAC 提供。100 Mb/s 和 1000 Mb/s 折算原始位率分别为 12.5 MB/s 和 125 MB/s，应用吞吐还受协议开销、DMA、缓存和 CPU 负载影响。百兆常用 MII/RMII，表内 HPM 的千兆路径用 RGMII。核对 MAC、PHY、MDIO 地址、时钟、RGMII 延时、磁性器件和连接器，分别实测协商速率、双工、丢包和应用吞吐。HPM6E80 按外置 PHY 设计，HPM6E8Y 等料号有不同的 PHY 配置。 |
| **EtherCAT 与 TSN** | EtherCAT ESC 用于从站。每个上线端口核对 PHY 和复用，联调检查状态机、WKC、DC 偏差和掉线时输出状态。HPM 的 TSN 交换机、通用 ENET MAC 和 EtherCAT ESC 需核对物理端口分配。 |
| **CAN / CAN FD** | 每一路配合适的总线收发器。FD 网络核对收发器数据段速率、仲裁段/数据段时序、BRS、终端和支线，典型高速 CAN 主干两端各 120 Ω。含经典 CAN 节点的网段使用经典帧。F103 的 CAN 与 USB 共享专用缓冲资源，方案中选择使用其中一种。 |
| **RS-485 / RS-422** | 接线前确认设备的 A/B 或正负脚定义。两线 RS-485 核对 DE、`/RE` 与发送完成时机，等待 UART 最后一个停止位发完再释放总线。四线 RS-422 的每个方向使用独立差分对，按单驱动器拓扑核对接收端终端。两者都按现场条件核对共模范围、参考地、隔离与保护。Modbus RTU 的地址、CRC、帧间隔在协议层验证。 |
| **SPI / I²C / UART** | SPI 逐从设备核对片选、CPOL/CPHA、数据位宽、时钟和 DMA。I²C 核对 7 位地址、上拉电阻、总线电容和时钟拉伸。UART 查逻辑电平、波特率、帧格式和 RTS/CTS 需求。XPI、Quad-SPI 及 ESP 的存储 SPI 优先保留给启动和外部存储。 |
| **PWM → ADC → 计算 → PWM** | 实测采样触发相位、ADC 转换与 DMA 完成时间、计算执行时间和 PWM 影子寄存器装载点。在目标负载下记录周期、抖动和保护输入到关断的时间。100 ps 和 184 ps 是 PWM 边沿调节步进。最小脉宽、板上输出误差和控制周期各需测量。 |
| **ADC / DAC / 比较器** | ADC 位数、采样速率、外部输入脚数和同时采样能力分别核对。测量输入建立时间、噪声和有效位数。DAC 查引脚、参考电压、负载、驱动与建立时间。需要连续模拟输出时选可外引的片上通道或外部 DAC。 |
| **EMIF / FEMC / FMC / PPI / uPP** | EMIF/FEMC/FMC 常用于外部存储或存储映射的 FPGA 寄存器，核对地址/数据位宽、片选、`OE/WE`、等待周期与电平。PPI/uPP 可按外设需求评估并行数据流。DSP 与 MCU 互通时统一数据宽度、字节序和寄存器偏移，C28x 还要核对 16 位可寻址单元与对端的字节地址换算。先验证固定寄存器和连续读写，再测 DMA 吞吐及超时恢复。 |
| **J-Link / JTAG / SWD / XDS** | JTAG 和 SWD 是目标侧调试接口，J-Link、ST-LINK 和 XDS 是探针产品。核对目标内核、具体料号、下载算法、软件包版本及接线。原理图留 VTref、GND、所需调试信号及复位，ESP 另查 GPIO JTAG 路由和相关 eFuse 配置。TI DSP 按 CCS 的芯片与 XDS 支持表配置。 |

需要外扩时，可用 **W5500** 为无片上 MAC 的 MCU 提供 10/100 Mb/s 铜口，主机吞吐按 SPI、固件与应用实测。外接 CAN FD 可评估 **MCP2518FD + CAN FD 收发器**，验证中断服务时间和突发报文下的 FIFO。外接 EtherCAT ESC 可评估 **LAN9252**，同步规划从站协议栈、ESI、PDO 和周期验收。

## 3. 典型原型与优先验证项

| 芯片 | 先做的原型 | 优先验证 |
|---|---|---|
| HPM6E80 | 多轴伺服、带 EtherCAT 从站的驱动或运动 IO | DC 同步、采样触发、PWM 硬件关断，以及千兆与 ESC 端口分配 |
| ESP32-C3 | Wi-Fi 传感节点、小型 RS-485 网关 | 发射电流峰值、重连时间、整板休眠电流及半双工收发切换 |
| ESP32-C6 | Thread/Zigbee/Matter 节点 | 所选协议栈、认证要求、配网重连与低功耗域外设 |
| ESP32-S3 | 小屏、摄像头或轻量推理 | 帧缓存峰值、PSRAM 带宽、Wi-Fi 并发和 ADC 采样 |
| STM32F103C8 | 基础 IO、串口、简单 CAN 节点 | 规格内的 Flash/SRAM 余量、引脚复用及 CAN/USB 使用方式 |
| STM32G474RE | FOC、数字电源、快速采样 | ADC 触发、采样噪声、HRTIM 输出、硬件关断及所需 DAC 引脚 |
| STM32H743ZI | 百兆网关、采集控制主板、带 SDRAM 的仪表 | ETH DMA 与缓存一致性、FMC 时序、网络满载时的控制周期 |
| TMS320F28388D | 多路 ePWM 实时控制、数字电源或带 EtherCAT 的驱动 | ePWM 同步、ADC SOC、Trip Zone、C28x/CM 外设归属及 EMIF 引脚 |
| TMS320C6748 | 音频处理、外部高速采集或 FPGA 数据处理 | McASP/McBSP/uPP 时序、EDMA3 与缓存一致性、EMIFA 和外部转换器吞吐 |

## 4. 原厂资料

- **HPM6E80** · [HPM6E00 数据手册](https://www.hpmicro.com/Public/Uploads/uploadfile/files/20250414/HPM6E00DSV010.pdf) · [HPM6E00 选型表](https://www.hpmicro.com/product-center/microcontroller/hpm6e00/6e00-selection-table) · [HPM6E00EVK 板级文档](https://github.com/hpmicro/hpm_sdk/blob/master/boards/hpm6e00evk/README_zh.rst)
- **ESP32** · [ESP32-C3 数据手册](https://documentation.espressif.com/esp32-c3_datasheet_en.pdf) · [ESP32-C6 数据手册](https://documentation.espressif.com/esp32-c6_datasheet_en.pdf) · [ESP32-S3 数据手册](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf) · [Espressif ESP-IDF 文档](https://docs.espressif.com/projects/esp-idf/en/stable/)
- **STM32** · [STM32F103C8 数据手册](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf) · [STM32G474RE 数据手册](https://www.st.com/resource/en/datasheet/stm32g474re.pdf) · [STM32H743ZI 数据手册](https://www.st.com/resource/en/datasheet/stm32h743zi.pdf) · [ST 官方封装与引脚数据](https://github.com/STMicroelectronics/STM32_open_pin_data)
- **TI DSP** · [TMS320F28388D 数据手册](https://www.ti.com/lit/ds/symlink/tms320f28388d.pdf) · [F28388D controlCARD](https://www.ti.com/tool/TMDSCNCD28388D) · [TMS320C6748 数据手册](https://www.ti.com/lit/ds/symlink/tms320c6748.pdf) · [TI XDS 调试探针](https://www.ti.com/tool/TMDSEMU110-U)
- **调试与扩展器件** · [SEGGER HPM6E80xVMx 支持页](https://www.segger.com/supported-devices/hpmicro/hpm6e/hpm6e80xvmx/) · [SEGGER HPM6E80xGNx 支持页](https://www.segger.com/supported-devices/hpmicro/hpm6e/hpm6e80xgnx/) · [SEGGER 的 Espressif 调试说明](https://kb.segger.com/Espressif) · [WIZnet W5500](https://docs.wiznet.io/Product/Chip/Ethernet/W5500) · [Microchip MCP2518FD](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/External-CAN-FD-Controller-with-SPI-Interface-DS20006027B.pdf) · [Microchip LAN9252](https://ww1.microchip.com/downloads/aemDocuments/documents/UNG/ProductDocuments/DataSheets/LAN9252-Data-Sheet-DS00001909.pdf)

## 延伸阅读

[MCU 固件与实时控制](../mcu-firmware-real-time-control/)说明如何将这些外设接成定时触发的控制链。

---

本文整理自《嵌入式 Linux 与 MCU 知识体系》专题笔记。返回[嵌入式 Linux 与 MCU 知识体系](../embedded-linux-mcu-knowledge-map/)。
