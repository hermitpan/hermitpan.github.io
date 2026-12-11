---
title: "Wireshark：协议解码与离线分析"
date: 2026-12-11T08:00:00+08:00
draft: false
slug: "wireshark-pcap-analysis"
weight: 36
description: "使用显示过滤器、TCP 流和时间参考分析抓包文件。"
summary: "使用显示过滤器、TCP 流和时间参考分析抓包文件。"
tags: ["抓包","协议分析"]
categories: ["Linux","通信"]
toc: true
---

## 从抓包文件定位目标流

打开一份来自自有测试网络的 pcap。在显示过滤器中输入业务端口或流索引。`tcp.stream` 的编号由该文件的解析结果生成，换文件后重新确认。

```text
tcp.port == 8080
tcp.stream == 0
tcp.analysis.retransmission || tcp.analysis.duplicate_ack
```

## 看握手、窗口和异常标记

先从 SYN、SYN/ACK、ACK 核对建立连接的时间线，再看有效数据、ACK、重传与接收窗口。用 Follow TCP Stream 查看对话的业务边界。TCP 分析标记由捕获到的流量推断，单向捕获、抓包丢弃和卸载都会影响判定。[Wireshark 用户指南](https://www.wireshark.org/docs/wsug_html_chunked/ChapterWork.html)

## 记录可复核的判断

给异常帧加注，保留其序号、方向、相对时间和对端观测。显示过滤器只改变当前视图。导出供协作者审阅时，确认导出范围和报文内容。

## 用同一条流量做离线复盘

打开上一步的 pcap，先用 `tcp.stream eq 0` 固定一条 TCP 会话，再看 TCP 分析标记与相邻时间戳。抓包过滤器决定哪些数据一开始就会保存，显示过滤器只是隐藏当前不关注的包。已停止采集的 pcap 用显示过滤器更方便。

演示流中 Seq 0 的请求在 0.200 s 得到 ACK，但响应要等 0.800 s。若看到 Retransmission，检查同一序号是否重复发送和 ACK 是否缺口；若没有重传，先到服务器一侧对齐应用日志。单侧抓包看不到链路另一端的真实发送时间。

[返回测试工具选型总览](../test-tools-overview/)
