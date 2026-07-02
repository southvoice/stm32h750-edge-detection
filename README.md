# STM32H750 Edge Detection Camera

基于 STM32H750VBTx 的边缘计算摄像头系统，采用 OV2640 摄像头，LCD 实时显示，SD 卡自动存储。

## 硬件

| 模块 | 型号 | 接口 |
|------|------|------|
| MCU | STM32H750VBTx | Cortex-M7, 480MHz |
| 摄像头 | OV2640 | DVP 8-bit → DCMI + DMA |
| 显示屏 | 1.69" IPS | SPI4 (ST7789V2), 240×280 |
| 存储 | MicroSD 卡 | SDMMC1 (4-bit, FatFs) |
| 串口 | USART1 | PA9/PA10, 115200 |

## 软件架构

```
FreeRTOS 任务流水线:
  dcmiTask (High)     → 采集帧 + 拷贝到 Display_Buffer
  detectTask (AboveNormal) → 灰度转换 + 帧差法运动检测 + 标记红色
  displayTask (Normal)→ LCD 显示 (60 FPS)
  sdTask (Low)        → 运动 >5% 时存 8-bit 灰度 BMP 到 SD 卡
```

## 功能

- 实时摄像头画面显示 (60 FPS)
- 帧差法运动检测
- Sobel 边缘检测（可切换）
- 连通域分析 + 物体框选
- 运动触发 SD 卡存储灰度 BMP (68KB/张)
- 串口调试输出

## 内存布局 (AXI SRAM, 512KB)

| 缓冲区 | 地址 | 大小 |
|--------|------|------|
| Camera_Buffer | 0x24000000 | 134KB |
| Display_Buffer | 0x24021000 | 134KB |
| CurrGray_Buffer | 0x24042000 | 66KB |
| PrevGray_Buffer | 0x24053000 | 66KB |
| SaveGray_Buffer | 0x24064000 | 66KB |

## 构建

- Keil MDK-ARM 5 (Arm Compiler 5)
- 打开 `MDK-ARM/CVersion.uvprojx`
- 编译并烧录

## 已知问题

1. HAL 库 `GetPCLK2Freq()` 在 H750 上返回 HCLK（未除 APB2 分频），导致串口波特率偏半。已在 `usart.c` 中手动修正 BRR。
2. SD 卡与 DCMI 共享 AXI 总线，写卡前需暂停摄像头采集。
3. FatFs 需 `FF_FS_TINY=1` 模式才能稳定工作。

## 许可

MIT License
