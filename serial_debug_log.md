# STM32H750 串口 115200 波特率异常排查记录

## 症状

- 代码配置 USART1 波特率 115200，但串口助手设 115200 收到乱码
- 串口助手设 57600 反而能正常显示数据
- 同一开发板，运行厂家参考例程时 115200 完全正常

## 排查过程

### 1. 初查：怀疑时钟配置错误

`SystemClock_Config` 中 PCLK2 = HCLK / 2 = 120MHz，USART1 的 BRR 应按 120MHz 算。但 `HAL_RCC_GetPCLK2Freq()` 返回 240MHz（等于 HCLK），看起来 APB2 分频器像没生效。

**诊断**：直接读硬件寄存器 `RCC->D2CFGR` → D2PPRE2 = 4，即分频器 /2 已正确写入硬件。`HAL_RCC_GetPCLK2Freq()` 返回错误。

**结论**：这不是分频器配置问题，是 HAL 库函数返回值与硬件实际不一致。

### 2. 第二步：怀疑电压调节导致 PLL 未完全锁频

参考例程的 VOS0 初始化使用两步过渡（VOS3 → VOS1 → VOS0），而 CubeMX 生成的代码只有单步跳转（VOS3 → VOS0）。H750 手册要求必须经过 VOS1 过渡。

```c
// 错误（CubeMX 默认生成）
__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

// 正确（参考例程做法）
__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}
__HAL_RCC_SYSCFG_CLK_ENABLE();
__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);
while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}
```

**修了，但没解决**。加上两步过渡后仍然只有 57600 能正常通信。

### 3. 第三步：对比参考例程——发现真正的根因

参考例程的 SystemClock_Config 和 usart.c 与用户项目的关键差异：

| 项目 | 参考例程（正常） | 用户项目（异常） |
|------|-----------------|-----------------|
| USART DMA | 无 | 有（DMA1_Stream0） |
| USART 中断 | 无 | 有（USART1_IRQn） |
| USART GPIO Pull | NOPULL | PULLUP |
| USART GPIO Speed | VERY_HIGH | MEDIUM |
| VOS0 初始化 | 两步过渡 | 单步跳转（后已修正） |
| PeriphCLKConfig | SystemClock_Config 中调用一次 | SystemClock_Config 和 MspInit 各调用一次 |
| `fputc` 超时 | 100ms | 100ms |

**将这些差异全部对齐后**，问题依旧。

### 4. 最终定位：HAL 库 BUG

在 STM32H750 的 HAL 库（特定版本）中，`HAL_RCC_GetPCLK2Freq()` 存在 BUG——它返回的值等于 HCLK（240MHz），而非 HCLK/D2PPRE2（120MHz）。

然而 `HAL_UART_Init` 内部调用 `UART_SetConfig`，该函数使用 `HAL_RCC_GetPCLK2Freq()` 的返回值计算 BRR：

```c
// HAL 内部实际执行
pclk = HAL_RCC_GetPCLK2Freq();           // 返回 240000000（错误，应为 120000000）
usartdiv = (pclk + baud/2) / baud;       // = (240M + 57600) / 115200 = 2083
huart->Instance->BRR = (uint16_t)usartdiv; // BRR = 0x0823 = 2083
```

- HAL **以为**时钟是 240MHz，算出 BRR = 2083
- 硬件**实际**时钟是 120MHz，实际波特率 = 120M / 2083 ≈ **57600**

USART1 BRR 在 STM32H7 上是 **16 位整数分频器**：`baud = usart_kernel_clock / BRR`。

这与 STM32F4 的 12.4 定点 BRR 格式不同——排查过程中曾误以为 BRR 是 12.4 格式，导致手动修正时算出了错误的值（乘以 16），反而让串口更不正常。

### 为什么参考例程正常但用户项目异常？

参考例程和用户项目使用的 HAL 库版本不同。用户通过 CubeMX 生成项目时自带的 HAL 版本存在此 BUG，而参考例程附带的是更早/更晚的已修复版本。两者的 `stm32h7xx_hal_uart.c` 代码几乎完全一致，但 RCC 相关函数的底层实现有差异。

## 解决方案

### 最终修改（仅 3 处）

**1. `main.c` — SystemClock_Config：VOS0 两步过渡**
```c
__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}
__HAL_RCC_SYSCFG_CLK_ENABLE();
__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);
while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}
```

**2. `main.c` — USART 初始化后直接修正 BRR**
```c
// 放在 MX_USART1_UART_Init() 之后
uint32_t real_pclk2 = HAL_RCC_GetHCLKFreq() >> 1U;  // HCLK/2 = 120MHz
uint32_t brr_new = (real_pclk2 + 115200U/2U) / 115200U;
huart1.Instance->BRR = (uint16_t)brr_new;
```

核心思路：不依赖有 BUG 的 `HAL_RCC_GetPCLK2Freq()`，直接用可靠的 `HAL_RCC_GetHCLKFreq()` 手动计算正确的 USART 时钟和 BRR。

**3. `usart.c` — 对齐参考例程**
- 移除 USART1 DMA 和中断初始化（参考例程不使用）
- GPIO 改为 NOPULL + VERY_HIGH

### 关键教训

1. **怀疑 HAL 库的返回值**：当 `HAL_RCC_Get*Freq()` 返回的值与预期不符时，直接读硬件寄存器确认（`RCC->D2CFGR` 等），不要盲信 HAL API。

2. **VOS0 必须两步切换**：CubeMX 生成的单步跳转代码在某些 H750 芯片上会导致 PLL 不稳定，即使看起来能运行也可能导致外设时钟异常。

3. **不同 STM32 系列的 BRR 格式不同**：F4 系列是 12.4 定点格式，H7 系列是 16 位整数格式。不能把 F4 的经验套到 H7 上。

4. **排查串口问题的最快方法**：在串口初始化后立即读取 `USART1->BRR` 寄存器值。结合已知的系统时钟，反算实际波特率 → 立即就能看到时钟和分频器是否匹配。

## 快速排查清单（今后遇到类似问题）

- [ ] 读 `RCC->D2CFGR`，检查 D2PPRE2 分频器值
- [ ] 读 `USART1->BRR`，反算实际波特率
- [ ] 读 `USART1->PRESC`，确认没有意外时钟预分频
- [ ] 检查 VOS0 是否两步过渡
- [ ] 对比一个已知正常的参考项目（同芯片、同 HAL 版本）
- [ ] 用 `HAL_RCC_GetHCLKFreq()` 替代有嫌疑的 `HAL_RCC_GetPCLK2Freq()` 来手动算 BRR
