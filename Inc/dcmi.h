/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    dcmi.h
  * @brief   This file contains all the function prototypes for
  *          the dcmi.c file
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
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __DCMI_H__
#define __DCMI_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "sccb.h"
#include "spi.h"
#include "lcd.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern DCMI_HandleTypeDef hdcmi;
extern DMA_HandleTypeDef hdma_dcmi;

/* frame completion flag, set by HAL_DCMI_FrameEventCallback() */
extern volatile uint8_t DCMI_FrameState;
extern volatile uint8_t OV2640_FPS;

/* USER CODE BEGIN Private defines */
/* OV2640 status codes */
#define OV2640_Success   0
#define OV2640_Error    -1
#define OV2640_Enable    1
#define OV2640_Disable   0

/* Pixel format */
#define Pixformat_RGB565  0
#define Pixformat_JPEG    1

/* Effect modes */
#define OV2640_Effect_Normal      0
#define OV2640_Effect_Negative    1
#define OV2640_Effect_BW          2
#define OV2640_Effect_BW_Negative 3

/* Sensor output: 400x300 (SVGA mode), cropped to 240x280 for LCD */
#define OV2640_Width      400
#define OV2640_Height     300

/* Display area */
#define Display_Width     LCD_Width
#define Display_Height    LCD_Height

/* DMA buffer size in 32-bit words: width*height*2/4 */
#define OV2640_BufferSize  (Display_Width * Display_Height * 2 / 4)

/* OV2640 register bank select */
#define OV2640_SEL_Registers  0xFF
#define OV2640_SEL_DSP        0x00
#define OV2640_SEL_SENSOR     0x01

/* DSP registers */
#define OV2640_DSP_RESET   0xE0
#define OV2640_DSP_BPADDR  0x7C
#define OV2640_DSP_BPDATA  0x7D

/* SENSOR registers */
#define OV2640_SENSOR_COM7  0x12
#define OV2640_SENSOR_REG04 0x04
#define OV2640_SENSOR_PIDH  0x0A
#define OV2640_SENSOR_PIDL  0x0B

/* CAMERPWDN pin control */
#define OV2640_PWDN_ON   HAL_GPIO_WritePin(CAMERPWDN_GPIO_Port, CAMERPWDN_Pin, GPIO_PIN_SET)
#define OV2640_PWDN_OFF  HAL_GPIO_WritePin(CAMERPWDN_GPIO_Port, CAMERPWDN_Pin, GPIO_PIN_RESET)

/* Frame buffers in AXI SRAM (512KB total, scatter excludes this region). */
#define Camera_Buffer    0x24000000  /* DMA capture, RGB565 134400 B */
#define Display_Buffer   0x24021000  /* LCD snapshot, 134400 B */
#define CurrGray_Buffer  0x24042000  /* current grayscale, 67200 B */
#define PrevGray_Buffer  0x24053000  /* previous grayscale, 67200 B */
#define SaveGray_Buffer  0x24064000  /* SD save queue (1 slot), 67200 B */
#define FRAME_BYTES      (Display_Width * Display_Height * 2)
#define GRAY_BYTES       (Display_Width * Display_Height)
/* USER CODE END Private defines */

void MX_DCMI_Init(void);

/* USER CODE BEGIN Prototypes */
void     OV2640_DMA_Init(void);
int8_t   DCMI_OV2640_Init(void);
void     OV2640_DMA_Transmit_Continuous(uint32_t DMA_Buffer, uint32_t DMA_BufferSize);
void     OV2640_DMA_Transmit_Snapshot(uint32_t DMA_Buffer, uint32_t DMA_BufferSize);
void     OV2640_DCMI_Suspend(void);
void     OV2640_DCMI_Resume(void);
void     OV2640_DCMI_Stop(void);
int8_t   OV2640_DCMI_Crop(uint16_t Displey_XSize, uint16_t Displey_YSize,
                          uint16_t Sensor_XSize, uint16_t Sensor_YSize);
void     OV2640_Reset(void);
uint16_t OV2640_ReadID(void);
void     OV2640_Config(const uint8_t (*ConfigData)[2]);
void     OV2640_Set_Pixformat(uint8_t pixformat);
int8_t   OV2640_Set_Framesize(uint16_t width, uint16_t height);
int8_t   OV2640_Set_Horizontal_Mirror(int8_t ConfigState);
int8_t   OV2640_Set_Vertical_Flip(int8_t ConfigState);
void     OV2640_Set_Saturation(int8_t Saturation);
void     OV2640_Set_Brightness(int8_t Brightness);
void     OV2640_Set_Contrast(int8_t Contrast);
void     OV2640_Set_Effect(uint8_t effect_Mode);
/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __DCMI_H__ */
