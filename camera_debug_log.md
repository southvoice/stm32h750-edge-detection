# STM32H750 + OV2640 摄像头画面显示调试记录

## 硬件平台
- MCU: STM32H750VBTx (480MHz, Cortex-M7)
- 摄像头: OV2640 (DVP 8-bit, SCCB 配置接口)
- LCD: 1.69" IPS 240×280, ST7789V2, SPI4 接口
- RTOS: FreeRTOS 10.3.1 (CMSIS-RTOS V2)

## 最终效果
- 摄像头 400×300 → DCMI 裁剪 → 240×280 → LCD 实时显示
- 帧率稳定在 60 FPS
- 双缓冲无撕裂

---

## 问题 1：摄像头初始化后 LCD 无画面

### 现象
`DCMI_OV2640_Init()` 返回成功（串口输出 `Camera OK`），但 LCD 始终停留在启动画面，FreeRTOS 任务没有更新 LCD。

### 排查过程
1. 对比参考工程（同开发板出厂例程）发现 `DCMI_OV2640_Init` 调用顺序不同
2. 串口添加 `printf` 发现 dcmiTask 启动后阻塞在 `ulTaskNotifyTake` 永不返回
3. 添加裸机忙等测试，发现 `DCMI_FrameState` 始终为 0——DCMI 帧中断从未触发

### 根因分析（多个子问题叠加）

#### 子问题 1.1：DMA 未启用 FIFO
CubeMX 生成的 DCMI DMA 配置中 `FIFOMode = DMA_FIFOMODE_DISABLE`。DCMI 连续数据流必须开 FIFO 缓冲，否则数据溢出导致 DMA 传输出错、帧中断永远不来。

**修复**：在 `HAL_DCMI_MspInit` 中设置：
```c
hdma_dcmi.Init.FIFOMode = DMA_FIFOMODE_ENABLE;
hdma_dcmi.Init.FIFOThreshold = DMA_FIFO_THRESHOLD_FULL;
```

#### 子问题 1.2：DCMI 初始化需要参考工程模式
参考工程把 DMA 初始化放在独立的 `OV2640_DMA_Init()` 函数中，使用 `DMA2_Stream7`。并且 `MX_DCMI_Init` 内部调用了两次 `HAL_DCMI_Init`（中间夹着 NVIC 配置）。

**修复**：
- `HAL_DCMI_MspInit` 只做 GPIO 配置 + PWDN 引脚初始化
- 独立 `OV2640_DMA_Init()` 函数配置 `DMA2_Stream7`，开 FIFO、链接到 DCMI
- `MX_DCMI_Init` 调用两次 `HAL_DCMI_Init`

#### 子问题 1.3：显式设置 RGB565 像素格式
OV2640 的 SVGA 配置寄存器表不一定包含 RGB565 DVP 输出模式，需要显式调用 `OV2640_Set_Pixformat(Pixformat_RGB565)`。

#### 子问题 1.4：DMA 缓冲区与全局变量冲突（核心问题）
Scatter 文件包含 `RW_IRAM2 0x24000000 0x00080000`，链接器将全局变量（`DCMI_FrameState`、`OV2640_FPS` 等）放到 AXI SRAM，而 `Camera_Buffer` 硬编码在 `0x24000000`。DMA 循环写入帧数据，把全局变量覆盖了。

**现象**：`DCMI_FrameState` 读取到 67、226 等随机值（被像素数据覆盖）。

**修复**：删除 scatter 文件中的 `RW_IRAM2` 段，所有全局变量放入 DTCM（0x20000000，128KB），AXI SRAM 仅用于 DMA 帧缓冲，两者不冲突。参考工程正是这样做的。

#### 子问题 1.5：中断回调在 FreeRTOS 启动前调用导致崩溃
DCMI DMA 在 `main()` 中（FreeRTOS 启动前）就开始捕获。第一帧完成后中断触发 `HAL_DCMI_FrameEventCallback`，其中调用 `vTaskNotifyGiveFromISR`。但此时 FreeRTOS 调度器尚未启动，调用 RTOS ISR API 导致 HardFault 重启。

**修复**：加调度器状态检查
```c
if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
    vTaskNotifyGiveFromISR(dcmiTaskHandle, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
```

---

## 问题 2：画面显示后卡顿

### 现象
摄像头画面能显示，但流畅几秒后会卡住片刻，然后恢复。

### 根因：单缓冲导致撕裂
DCMI DMA 以 CIRCULAR 模式连续写入 `Camera_Buffer`，displayTask 直接从同一缓冲区读数据刷 LCD。LCD 刷新一帧约 18ms，期间 DMA 已写入 1-2 帧新数据，导致画面撕裂和非均匀帧率。

### 修复：双缓冲
```c
#define Camera_Buffer   0x24000000  // DMA 采集
#define Display_Buffer  0x24040000  // LCD 显示快照
```

dcmiTask 在每帧中断后将 `Camera_Buffer` 内容 `memcpy` 到 `Display_Buffer`，displayTask 从 `Display_Buffer` 读取完整快照显示。快照内数据一致，无撕裂。

---

## 问题 3：串口 115200 波特率异常

详见 [serial_debug_log.md](serial_debug_log.md)。

简要回顾：
- 根因：`HAL_RCC_GetPCLK2Freq()` 在 H750 上返回 HCLK 值（240MHz）而非 HCLK/2（120MHz）
- H7 的 USART BRR 是 16 位整数分频器：`baud = ker_ck / BRR`
- HAL 按 240MHz 算端口，实际时钟 120MHz，波特率腰斩为 57600
- 修复：在 `MX_USART1_UART_Init` 末尾手动计算正确 BRR 写入寄存器
- 额外修复：VOS0 必须两步过渡（VOS3→VOS1→VOS0）

---

## 关键技术决策

| 决策 | 选择 | 原因 |
|------|------|------|
| DMA 流 | DMA2_Stream7 | 与参考工程一致，避免兼容性问题 |
| 像素格式 | RGB565 | OV2640 DVP 原生支持，DCMI 8-bit 模式下 2 字节/像素 |
| 内存布局 | 全局变量在 DTCM，帧缓冲在 AXI SRAM | 避免 DMA 覆盖变量，参考工程做法 |
| 双缓冲方式 | memcpy 快照 | 无需停止 DMA，实现简单 |
| 裁剪方式 | DCMI 硬件裁剪 (Crop) | 减少 DMA 传输量（只传 240×280），降低总线负载 |

## 数据流架构

```
OV2640 ──DVP──> DCMI ──DMA2_Stream7(Circular)──> Camera_Buffer (AXI SRAM)
                                                       │
              HAL_DCMI_FrameEventCallback()             │
                ├── DCMI_FrameState=1, FPS++          │
                └── vTaskNotifyGiveFromISR ────────────┘
                                                       │
                                                dcmiTask (High)
                                                ├── Invalidate D-Cache
                                                ├── memcpy → Display_Buffer
                                                └── semFrameReady 释放
                                                       │
                                                displayTask (Normal)
                                                ├── LCD_CopyBuffer(Display_Buffer)
                                                └── 叠加 FPS 文字
```

## 教训总结

1. **对比能用的参考工程**——同一个硬件上能跑通的代码是唯一权威答案。遇到问题时优先逐行对比初始化序列，而不是靠猜想修。
2. **Scatter 文件决定内存布局**——硬编码地址的 DMA 缓冲区必须和链接器的变量分配区域隔离，否则 DMA 静默覆盖全局变量导致诡异 bug。
3. **中断回调注意执行时序**——在 FreeRTOS 启动前启动的外设，其中断里不能调 RTOS API，必须加调度器状态检查。
4. **DCMI 必须开 DMA FIFO**——连续高速数据流的 DMA 如果不加 FIFO 缓冲会造成数据丢失甚至传输永久停止。
