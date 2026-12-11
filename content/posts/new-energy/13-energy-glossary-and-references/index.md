---
title: "新能源术语、公式与参考资料"
date: 2026-12-11T00:00:00+08:00
draft: false
slug: "energy-glossary-and-references"
weight: 13
description: "汇总新能源专题常用缩写、计算口径、容易混淆的概念及原厂资料。"
summary: "汇总新能源专题常用缩写、计算口径、容易混淆的概念及原厂资料。"
tags: ["术语","功率测量","参考资料"]
categories: ["新能源"]
toc: true
---

## 常用缩写

| 缩写 | 名称 | 使用场景 |
|---|---|---|
| BMS、AFE | 电池管理系统、模拟前端 | 采集单体电压、温度、电流以及管理和通信 |
| PCS、EMS | 储能变流器、能量管理系统 | 功率变换和能量调度 |
| DUT、OBC、UPS | 被测设备、车载充电机、不间断电源 | 交流与直流台架的常见设备 |
| SOC、SOH、SOP | 荷电状态、健康状态、可用功率状态 | BMS 估算和限值管理，记录定义和时间窗口 |
| OCV、DCIR、ACIR、EIS | 开路电压、直流内阻、交流内阻、电化学阻抗谱 | 电池特性测量和参数辨识 |
| HPPC | 混合脉冲功率特性 | 在不同 SOC 下评估充电和放电的脉冲响应 |
| CC、CV、CP、CR | 恒流、恒压、恒功率、恒阻 | 设备控制模式，结合优先级和限值读回 |
| RMS、THD、PF、CF | 有效值、总谐波畸变率、功率因数、波峰因数 | 交流测量，记录时间窗和定义 |

## 公式速查

| 量 | 表达式 | 前提 |
|---|---|---|
| 恒流电荷、恒功率能量 | `Ah = abs(I) × 小时`，`Wh = abs(P) × 小时` | 电流或功率在该段恒定，否则积分 |
| 直流有功功率 | `P = V × I` | 符号随测点和电流参考方向 |
| 交流有功功率 | `P = mean(v × i)` | 电压电流同步采样，注明平均窗口 |
| 单相视在功率 | `S = Vrms × Irms` | 分相或单相，单位 VA |
| 脉冲内阻 | `R = abs(ΔV) / abs(ΔI)` | 同时标注温度、SOC、脉冲幅值与延时 |
| 能量效率 | `η = E输出 / E输入` | 测量边界、计量窗口和初末状态相匹配 |

## 早期笔记校订

| 知识点 | 纳入本体系的表达 |
|---|---|
| 充放电时的正极与负极 | 正负极名称固定。放电时负极是发生氧化的阳极，正极是发生还原的阴极。充电时反应角色交换 |
| 18650、电芯材料和内部保护 | 18650 是尺寸系列。正负极材料、集流体和盖帽保护按具体型号确认 |
| LFP 充电与 1C 的时长 | 充电是否使用 CV 阶段由型号和工艺决定。1C 是额定容量归一化后的电流，实际时间受截止条件与恒压阶段影响 |
| 裸电芯和带板成品 | 裸电芯由测试通道或外部充放电设备控制。带板产品需要同时识别电芯端状态、保护切断与使用端电压 |
| 功率型负载和电池模拟 | CP 放电对应电压越低、电流需求越大。模拟电池可同时定义端电压响应、SOC 和功率边界 |
| 低温、过充、过放和热风险 | 按具体电芯规格书定义温度和电压运行窗口。低温充电析锂、深度过放与热失控分别由适用试验和保护方案处理 |

## 电池与 BMS

1. 储能系统和电池技术背景。 [美国能源部储能专题](https://www.energy.gov/oe/energy-storage) · [美国太平洋西北国家实验室储能研究](https://www.pnnl.gov/energy-storage)
2. 以实际电芯数据表核对尺寸、标称容量、电流和温区。 [Molicel INR-18650-P28A 产品页和数据表](https://www.molicel.com/product/inr-18650-p28a/)
3. 单节过充、过放和过流保护器件示例。 [TI BQ2970](https://www.ti.com/product/BQ2970)
4. 多串电池监测、均衡和保护器件示例。 [TI BQ76952](https://www.ti.com/product/BQ76952)

## 电池试验

5. 电动车用电池性能和 HPPC 程序。 [INL Battery Test Manual for Electric Vehicles, Revision 3](https://inldigitallibrary.inl.gov/content/uploads/50/2026/04/6492291.pdf)
6. 道路电动车推进用二次锂离子电芯性能试验。 [IEC 62660-1](https://webstore.iec.ch/en/catalogsearch/result/?q=IEC%2062660-1)
7. 工业应用二次锂电池及电池组安全要求。 [IEC 62619](https://webstore.iec.ch/en/catalogsearch/result/?q=IEC%2062619)

## 电能质量与抗扰度

8. 谐波、间谐波和低频电网信号抗扰度。 [IEC 61000-4-13](https://webstore.iec.ch/en/catalogsearch/result/?q=IEC%2061000-4-13)
9. 谐波和间谐波测量及测量仪器。 [IEC 61000-4-7](https://webstore.iec.ch/en/catalogsearch/result/?q=IEC%2061000-4-7)
10. 电压暂降、短时中断和电压变化试验。常用分界是每相额定输入电流不超过 16 A 或超过 16 A，采用版本及适用性按试验项目确定。 [IEC 61000-4-11](https://webstore.iec.ch/en/catalogsearch/result/?q=IEC%2061000-4-11) · [IEC 61000-4-34](https://webstore.iec.ch/en/catalogsearch/result/?q=IEC%2061000-4-34)

## 设备说明

在厂商站内按系列和具体子型号查产品手册与编程手册。核对固件、选件、订购配置、模式和功率范围。

11. 双向交流源载与电网模拟，检索 IT7900P 系列。 [ITECH 官方站](https://www.itechate.com/en/)
12. 回馈式电网模拟器，检索 61800 系列。 [Chroma 官方站](https://www.chromaate.com/en/)
13. 可编程交流电源与扰动发生功能，检索 61500 系列。 [Chroma 官方站](https://www.chromaate.com/en/)
14. 双向直流电源，检索 IT6000C 系列，并核对电池模拟所需软件和功能。 [ITECH 官方站](https://www.itechate.com/en/)
15. 电芯充放电和数据采集系统，检索 17011 系列。 [Chroma 官方站](https://www.chromaate.com/en/)

---

本文整理自《新能源知识体系》专题笔记。回到[新能源专题导读](../energy-storage-study-guide/)。
