/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    dcmi.c
  * @brief   This file provides code for the configuration
  *          of the DCMI instances.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "dcmi.h"

/* USER CODE BEGIN 0 */
#include <stdio.h>
#include "dcmi_ov2640_cfg.h"

volatile uint8_t DCMI_FrameState = 0;
volatile uint8_t OV2640_FPS;
/* USER CODE END 0 */

DCMI_HandleTypeDef hdcmi;
DMA_HandleTypeDef hdma_dcmi;

/* DCMI init function */
void MX_DCMI_Init(void)
{

  /* USER CODE BEGIN DCMI_Init 0 */

  /* USER CODE END DCMI_Init 0 */

  /* USER CODE BEGIN DCMI_Init 1 */

  /* USER CODE END DCMI_Init 1 */
  hdcmi.Instance = DCMI;
  hdcmi.Init.SynchroMode = DCMI_SYNCHRO_HARDWARE;
  hdcmi.Init.PCKPolarity = DCMI_PCKPOLARITY_FALLING;
  hdcmi.Init.VSPolarity = DCMI_VSPOLARITY_LOW;
  hdcmi.Init.HSPolarity = DCMI_HSPOLARITY_LOW;
  hdcmi.Init.CaptureRate = DCMI_CR_ALL_FRAME;
  hdcmi.Init.ExtendedDataMode = DCMI_EXTEND_DATA_8B;
  hdcmi.Init.JPEGMode = DCMI_JPEG_DISABLE;
  hdcmi.Init.ByteSelectMode = DCMI_BSM_ALL;
  hdcmi.Init.ByteSelectStart = DCMI_OEBS_ODD;
  hdcmi.Init.LineSelectMode = DCMI_LSM_ALL;
  hdcmi.Init.LineSelectStart = DCMI_OELS_ODD;
  HAL_DCMI_Init(&hdcmi);

  HAL_NVIC_SetPriority(DCMI_IRQn, 6, 0);
  HAL_NVIC_EnableIRQ(DCMI_IRQn);

  if (HAL_DCMI_Init(&hdcmi) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DCMI_Init 2 */

  /* USER CODE END DCMI_Init 2 */

}

void HAL_DCMI_MspInit(DCMI_HandleTypeDef* dcmiHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(dcmiHandle->Instance==DCMI)
  {
  /* USER CODE BEGIN DCMI_MspInit 0 */
    /* PWDN pin init — keep camera powered down during DCMI init */
    OV2640_PWDN_ON;
    GPIO_InitStruct.Pin   = CAMERPWDN_Pin;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(CAMERPWDN_GPIO_Port, &GPIO_InitStruct);
  /* USER CODE END DCMI_MspInit 0 */
    /* DCMI clock enable */
    __HAL_RCC_DCMI_CLK_ENABLE();

    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**DCMI GPIO Configuration
    PE4     ------> DCMI_D4
    PE5     ------> DCMI_D6
    PE6     ------> DCMI_D7
    PA4     ------> DCMI_HSYNC
    PA6     ------> DCMI_PIXCLK
    PC6     ------> DCMI_D0
    PC7     ------> DCMI_D1
    PD3     ------> DCMI_D5
    PB7     ------> DCMI_VSYNC
    PE0     ------> DCMI_D2
    PE1     ------> DCMI_D3
    */
    GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_0
                          |GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_6;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN DCMI_MspInit 1 */

  /* USER CODE END DCMI_MspInit 1 */
  }
}

void HAL_DCMI_MspDeInit(DCMI_HandleTypeDef* dcmiHandle)
{

  if(dcmiHandle->Instance==DCMI)
  {
  /* USER CODE BEGIN DCMI_MspDeInit 0 */

  /* USER CODE END DCMI_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_DCMI_CLK_DISABLE();

    /**DCMI GPIO Configuration
    PE4     ------> DCMI_D4
    PE5     ------> DCMI_D6
    PE6     ------> DCMI_D7
    PA4     ------> DCMI_HSYNC
    PA6     ------> DCMI_PIXCLK
    PC6     ------> DCMI_D0
    PC7     ------> DCMI_D1
    PD3     ------> DCMI_D5
    PB7     ------> DCMI_VSYNC
    PE0     ------> DCMI_D2
    PE1     ------> DCMI_D3
    */
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_0
                          |GPIO_PIN_1);

    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_4|GPIO_PIN_6);

    HAL_GPIO_DeInit(GPIOC, GPIO_PIN_6|GPIO_PIN_7);

    HAL_GPIO_DeInit(GPIOD, GPIO_PIN_3);

    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_7);

    /* DCMI interrupt Deinit */
    HAL_NVIC_DisableIRQ(DCMI_IRQn);
    HAL_NVIC_DisableIRQ(DMA2_Stream7_IRQn);
  /* USER CODE BEGIN DCMI_MspDeInit 1 */

  /* USER CODE END DCMI_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"

extern osThreadId_t dcmiTaskHandle;

static void OV2640_Delay(volatile uint32_t Delay)
{
    while (Delay--) {
        volatile uint16_t i;
        for (i = 0; i < 40000; i++);
    }
}

/* ==================== OV2640 Init ==================== */

int8_t DCMI_OV2640_Init(void)
{
    uint16_t Device_ID;

    SCCB_GPIO_Config();
    OV2640_DMA_Init();
    OV2640_Reset();
    Device_ID = OV2640_ReadID();

    if ((Device_ID == 0x2640) || (Device_ID == 0x2642)) {
        printf("OV2640 OK, ID:0x%X\r\n", Device_ID);
        OV2640_Config(OV2640_SVGA_Config);
        OV2640_Set_Pixformat(Pixformat_RGB565);
        OV2640_Set_Framesize(OV2640_Width, OV2640_Height);
        OV2640_DCMI_Crop(Display_Width, Display_Height, OV2640_Width, OV2640_Height);
        return OV2640_Success;
    } else {
        printf("OV2640 ERR, ID:0x%X\r\n", Device_ID);
        return OV2640_Error;
    }
}

/* ==================== DMA Transmit ==================== */

/* Separate DMA init matching reference project — uses DMA2_Stream7 */
void OV2640_DMA_Init(void)
{
    __HAL_RCC_DMA2_CLK_ENABLE();
    hdma_dcmi.Instance                 = DMA2_Stream7;
    hdma_dcmi.Init.Request             = DMA_REQUEST_DCMI;
    hdma_dcmi.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    hdma_dcmi.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_dcmi.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_dcmi.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
    hdma_dcmi.Init.MemDataAlignment    = DMA_MDATAALIGN_WORD;
    hdma_dcmi.Init.Mode                = DMA_CIRCULAR;
    hdma_dcmi.Init.Priority            = DMA_PRIORITY_LOW;
    hdma_dcmi.Init.FIFOMode            = DMA_FIFOMODE_ENABLE;
    hdma_dcmi.Init.FIFOThreshold       = DMA_FIFO_THRESHOLD_FULL;
    hdma_dcmi.Init.MemBurst            = DMA_MBURST_SINGLE;
    hdma_dcmi.Init.PeriphBurst         = DMA_PBURST_SINGLE;
    HAL_DMA_Init(&hdma_dcmi);
    __HAL_LINKDMA(&hdcmi, DMA_Handle, hdma_dcmi);
    HAL_NVIC_SetPriority(DMA2_Stream7_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(DMA2_Stream7_IRQn);
}

void OV2640_DMA_Transmit_Continuous(uint32_t DMA_Buffer, uint32_t DMA_BufferSize)
{
    hdma_dcmi.Init.Mode = DMA_CIRCULAR;
    HAL_DMA_Init(&hdma_dcmi);
    HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_CONTINUOUS,
                       (uint32_t)DMA_Buffer, DMA_BufferSize);
}

void OV2640_DMA_Transmit_Snapshot(uint32_t DMA_Buffer, uint32_t DMA_BufferSize)
{
    hdma_dcmi.Init.Mode = DMA_NORMAL;
    HAL_DMA_Init(&hdma_dcmi);
    HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_SNAPSHOT,
                       (uint32_t)DMA_Buffer, DMA_BufferSize);
}

void OV2640_DCMI_Suspend(void) { HAL_DCMI_Suspend(&hdcmi); }

void OV2640_DCMI_Resume(void)
{
    hdcmi.State = HAL_DCMI_STATE_BUSY;
    hdcmi.Instance->CR |= DCMI_CR_CAPTURE;
}

void OV2640_DCMI_Stop(void) { HAL_DCMI_Stop(&hdcmi); }

/* ==================== DCMI Crop ==================== */

int8_t OV2640_DCMI_Crop(uint16_t Displey_XSize, uint16_t Displey_YSize,
                        uint16_t Sensor_XSize, uint16_t Sensor_YSize)
{
    uint16_t DCMI_X_Offset, DCMI_Y_Offset, DCMI_CAPCNT, DCMI_VLINE;

    if ((Displey_XSize >= Sensor_XSize) || (Displey_YSize >= Sensor_YSize))
        return OV2640_Error;

    DCMI_X_Offset = Sensor_XSize - Displey_XSize;
    DCMI_Y_Offset = (Sensor_YSize - Displey_YSize) / 2 - 1;
    DCMI_CAPCNT   = Displey_XSize * 2 - 1;
    DCMI_VLINE    = Displey_YSize - 1;

    HAL_DCMI_ConfigCrop(&hdcmi, DCMI_X_Offset, DCMI_Y_Offset,
                        DCMI_CAPCNT, DCMI_VLINE);
    HAL_DCMI_EnableCrop(&hdcmi);
    return OV2640_Success;
}

/* ==================== OV2640 Reset / ID ==================== */

void OV2640_Reset(void)
{
    OV2640_Delay(5);
    OV2640_PWDN_OFF;
    OV2640_Delay(5);

    SCCB_WriteReg(OV2640_SEL_Registers, OV2640_SEL_SENSOR);
    SCCB_WriteReg(OV2640_SENSOR_COM7, 0x80);
    OV2640_Delay(10);
}

uint16_t OV2640_ReadID(void)
{
    uint8_t PID_H, PID_L;
    SCCB_WriteReg(OV2640_SEL_Registers, OV2640_SEL_SENSOR);
    PID_H = SCCB_ReadReg(OV2640_SENSOR_PIDH);
    PID_L = SCCB_ReadReg(OV2640_SENSOR_PIDL);
    return (PID_H << 8) | PID_L;
}

/* ==================== OV2640 Config ==================== */

void OV2640_Config(const uint8_t (*ConfigData)[2])
{
    uint32_t i;
    for (i = 0; ConfigData[i][0]; i++)
        SCCB_WriteReg(ConfigData[i][0], ConfigData[i][1]);
}

void OV2640_Set_Pixformat(uint8_t pixformat)
{
    const uint8_t (*ConfigData)[2];
    uint32_t i;
    switch (pixformat) {
    case Pixformat_RGB565: ConfigData = OV2640_RGB565_Config; break;
    case Pixformat_JPEG:   ConfigData = OV2640_JPEG_Config;   break;
    default: return;
    }
    for (i = 0; ConfigData[i][0]; i++)
        SCCB_WriteReg(ConfigData[i][0], ConfigData[i][1]);
}

int8_t OV2640_Set_Framesize(uint16_t width, uint16_t height)
{
    if ((width % 4) || (height % 4))
        return OV2640_Error;
    SCCB_WriteReg(OV2640_SEL_Registers, OV2640_SEL_DSP);
    SCCB_WriteReg(0x5A, width / 4  & 0xFF);
    SCCB_WriteReg(0x5B, height / 4 & 0xFF);
    SCCB_WriteReg(0x5C, (width / 4 >> 8 & 0x03) | (height / 4 >> 6 & 0x04));
    SCCB_WriteReg(OV2640_DSP_RESET, 0x00);
    return OV2640_Success;
}

int8_t OV2640_Set_Horizontal_Mirror(int8_t ConfigState)
{
    uint8_t reg;
    SCCB_WriteReg(OV2640_SEL_Registers, OV2640_SEL_SENSOR);
    reg = SCCB_ReadReg(OV2640_SENSOR_REG04);
    if (ConfigState == OV2640_Enable)
        reg |= 0x80;
    else
        reg &= ~0x80;
    return SCCB_WriteReg(OV2640_SENSOR_REG04, reg);
}

int8_t OV2640_Set_Vertical_Flip(int8_t ConfigState)
{
    uint8_t reg;
    SCCB_WriteReg(OV2640_SEL_Registers, OV2640_SEL_SENSOR);
    reg = SCCB_ReadReg(OV2640_SENSOR_REG04);
    if (ConfigState == OV2640_Enable)
        reg |= 0x40 | 0x10;
    else
        reg &= ~(0x40 | 0x10);
    return SCCB_WriteReg(OV2640_SENSOR_REG04, reg);
}

/* ==================== OV2640 Image Adjust ==================== */

void OV2640_Set_Saturation(int8_t Saturation)
{
    SCCB_WriteReg(OV2640_SEL_Registers, OV2640_SEL_DSP);
    switch (Saturation) {
    case  2: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x02); SCCB_WriteReg(OV2640_DSP_BPADDR,0x03); SCCB_WriteReg(OV2640_DSP_BPDATA,0x68); SCCB_WriteReg(OV2640_DSP_BPDATA,0x68); break;
    case  1: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x02); SCCB_WriteReg(OV2640_DSP_BPADDR,0x03); SCCB_WriteReg(OV2640_DSP_BPDATA,0x58); SCCB_WriteReg(OV2640_DSP_BPDATA,0x58); break;
    case  0: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x02); SCCB_WriteReg(OV2640_DSP_BPADDR,0x03); SCCB_WriteReg(OV2640_DSP_BPDATA,0x48); SCCB_WriteReg(OV2640_DSP_BPDATA,0x48); break;
    case -1: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x02); SCCB_WriteReg(OV2640_DSP_BPADDR,0x03); SCCB_WriteReg(OV2640_DSP_BPDATA,0x38); SCCB_WriteReg(OV2640_DSP_BPDATA,0x38); break;
    case -2: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x02); SCCB_WriteReg(OV2640_DSP_BPADDR,0x03); SCCB_WriteReg(OV2640_DSP_BPDATA,0x28); SCCB_WriteReg(OV2640_DSP_BPDATA,0x28); break;
    default: break;
    }
}

void OV2640_Set_Brightness(int8_t Brightness)
{
    SCCB_WriteReg(OV2640_SEL_Registers, OV2640_SEL_DSP);
    switch (Brightness) {
    case  2: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x04); SCCB_WriteReg(OV2640_DSP_BPADDR,0x09); SCCB_WriteReg(OV2640_DSP_BPDATA,0x40); SCCB_WriteReg(OV2640_DSP_BPDATA,0x00); break;
    case  1: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x04); SCCB_WriteReg(OV2640_DSP_BPADDR,0x09); SCCB_WriteReg(OV2640_DSP_BPDATA,0x30); SCCB_WriteReg(OV2640_DSP_BPDATA,0x00); break;
    case  0: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x04); SCCB_WriteReg(OV2640_DSP_BPADDR,0x09); SCCB_WriteReg(OV2640_DSP_BPDATA,0x20); SCCB_WriteReg(OV2640_DSP_BPDATA,0x00); break;
    case -1: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x04); SCCB_WriteReg(OV2640_DSP_BPADDR,0x09); SCCB_WriteReg(OV2640_DSP_BPDATA,0x10); SCCB_WriteReg(OV2640_DSP_BPDATA,0x00); break;
    case -2: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x04); SCCB_WriteReg(OV2640_DSP_BPADDR,0x09); SCCB_WriteReg(OV2640_DSP_BPDATA,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x00); break;
    default: break;
    }
}

void OV2640_Set_Contrast(int8_t Contrast)
{
    SCCB_WriteReg(OV2640_SEL_Registers, OV2640_SEL_DSP);
    switch (Contrast) {
    case  2: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x04); SCCB_WriteReg(OV2640_DSP_BPADDR,0x07); SCCB_WriteReg(OV2640_DSP_BPDATA,0x20); SCCB_WriteReg(OV2640_DSP_BPADDR,0x28); SCCB_WriteReg(OV2640_DSP_BPDATA,0x0C); SCCB_WriteReg(OV2640_DSP_BPDATA,0x06); break;
    case  1: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x04); SCCB_WriteReg(OV2640_DSP_BPADDR,0x07); SCCB_WriteReg(OV2640_DSP_BPDATA,0x20); SCCB_WriteReg(OV2640_DSP_BPADDR,0x24); SCCB_WriteReg(OV2640_DSP_BPDATA,0x16); SCCB_WriteReg(OV2640_DSP_BPDATA,0x06); break;
    case  0: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x04); SCCB_WriteReg(OV2640_DSP_BPADDR,0x07); SCCB_WriteReg(OV2640_DSP_BPDATA,0x20); SCCB_WriteReg(OV2640_DSP_BPADDR,0x20); SCCB_WriteReg(OV2640_DSP_BPDATA,0x20); SCCB_WriteReg(OV2640_DSP_BPDATA,0x06); break;
    case -1: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x04); SCCB_WriteReg(OV2640_DSP_BPADDR,0x07); SCCB_WriteReg(OV2640_DSP_BPDATA,0x20); SCCB_WriteReg(OV2640_DSP_BPADDR,0x1C); SCCB_WriteReg(OV2640_DSP_BPDATA,0x2A); SCCB_WriteReg(OV2640_DSP_BPDATA,0x06); break;
    case -2: SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x04); SCCB_WriteReg(OV2640_DSP_BPADDR,0x07); SCCB_WriteReg(OV2640_DSP_BPDATA,0x20); SCCB_WriteReg(OV2640_DSP_BPADDR,0x18); SCCB_WriteReg(OV2640_DSP_BPDATA,0x34); SCCB_WriteReg(OV2640_DSP_BPDATA,0x06); break;
    default: break;
    }
}

void OV2640_Set_Effect(uint8_t effect_Mode)
{
    SCCB_WriteReg(OV2640_SEL_Registers, OV2640_SEL_DSP);
    switch (effect_Mode) {
    case OV2640_Effect_Normal:       SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x00); SCCB_WriteReg(OV2640_DSP_BPADDR,0x05); SCCB_WriteReg(OV2640_DSP_BPDATA,0x80); SCCB_WriteReg(OV2640_DSP_BPDATA,0x80); break;
    case OV2640_Effect_Negative:     SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x40); SCCB_WriteReg(OV2640_DSP_BPADDR,0x05); SCCB_WriteReg(OV2640_DSP_BPDATA,0x80); SCCB_WriteReg(OV2640_DSP_BPDATA,0x80); break;
    case OV2640_Effect_BW:           SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x18); SCCB_WriteReg(OV2640_DSP_BPADDR,0x05); SCCB_WriteReg(OV2640_DSP_BPDATA,0x80); SCCB_WriteReg(OV2640_DSP_BPDATA,0x80); break;
    case OV2640_Effect_BW_Negative:  SCCB_WriteReg(OV2640_DSP_BPADDR,0x00); SCCB_WriteReg(OV2640_DSP_BPDATA,0x58); SCCB_WriteReg(OV2640_DSP_BPADDR,0x05); SCCB_WriteReg(OV2640_DSP_BPDATA,0x80); SCCB_WriteReg(OV2640_DSP_BPDATA,0x80); break;
    default: break;
    }
}

/* ==================== DCMI Callbacks ==================== */

void HAL_DCMI_FrameEventCallback(DCMI_HandleTypeDef *hdcmi)
{
    static uint32_t DCMI_Tick = 0;
    static uint8_t  DCMI_Frame_Count = 0;

    if (HAL_GetTick() - DCMI_Tick >= 1000) {
        DCMI_Tick = HAL_GetTick();
        OV2640_FPS = DCMI_Frame_Count;
        DCMI_Frame_Count = 0;
    }
    DCMI_Frame_Count++;
    DCMI_FrameState = 1;

    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        vTaskNotifyGiveFromISR(dcmiTaskHandle, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

void HAL_DCMI_ErrorCallback(DCMI_HandleTypeDef *hdcmi)
{
    /* Can add error logging here if needed */
}

/* USER CODE END 1 */
