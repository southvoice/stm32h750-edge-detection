/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "dcmi.h"
#include "lcd.h"
#include "ff.h"
#include "sd_diskio.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
osSemaphoreId_t semFrameReady;
osSemaphoreId_t semDetectReady;
osSemaphoreId_t semSaveTrigger;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityRealtime,
};
/* Definitions for dcmiTask */
osThreadId_t dcmiTaskHandle;
const osThreadAttr_t dcmiTask_attributes = {
  .name = "dcmiTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for detectTask */
osThreadId_t detectTaskHandle;
const osThreadAttr_t detectTask_attributes = {
  .name = "detectTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for displayTask */
osThreadId_t displayTaskHandle;
const osThreadAttr_t displayTask_attributes = {
  .name = "displayTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for sdTask */
osThreadId_t sdTaskHandle;
const osThreadAttr_t sdTask_attributes = {
  .name = "sdTask",
  .stack_size = 8192 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartDcmiTask(void *argument);
void StartDetectTask(void *argument);
void StartDisplayTask(void *argument);
void StartSdTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  semFrameReady = osSemaphoreNew(1, 0, NULL);
  semDetectReady = osSemaphoreNew(1, 0, NULL);
  semSaveTrigger = osSemaphoreNew(1, 0, NULL);
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of dcmiTask */
  dcmiTaskHandle = osThreadNew(StartDcmiTask, NULL, &dcmiTask_attributes);

  /* creation of detectTask */
  detectTaskHandle = osThreadNew(StartDetectTask, NULL, &detectTask_attributes);

  /* creation of displayTask */
  displayTaskHandle = osThreadNew(StartDisplayTask, NULL, &displayTask_attributes);

  /* creation of sdTask */
  sdTaskHandle = osThreadNew(StartSdTask, NULL, &sdTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  for(;;)
  {
    osDelay(100);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartDcmiTask */
/**
* @brief Function implementing the dcmiTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartDcmiTask */
void StartDcmiTask(void *argument)
{
  /* USER CODE BEGIN StartDcmiTask */
  /* Start DCMI capture → DMA writes to Camera_Buffer (0x24000000) */
  OV2640_DMA_Transmit_Continuous(Camera_Buffer, OV2640_BufferSize);

  for(;;)
  {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    SCB_InvalidateDCache_by_Addr((uint32_t *)Camera_Buffer, FRAME_BYTES);
    memcpy((void *)Display_Buffer, (void *)Camera_Buffer, FRAME_BYTES);
    osSemaphoreRelease(semDetectReady);
  }
  /* USER CODE END StartDcmiTask */
}

/* USER CODE BEGIN Header_StartDetectTask */
/**
* @brief Function implementing the detectTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartDetectTask */
void StartDetectTask(void *argument)
{
  /* USER CODE BEGIN StartDetectTask */
  #define MOTION_THRESHOLD    25
  #define MOTION_RATIO        0.01f
  #define SAVE_RATIO          0.05f   /* motion > 5% → trigger save */

  uint8_t *prev = (uint8_t *)PrevGray_Buffer;
  uint8_t *curr = (uint8_t *)CurrGray_Buffer;
  uint8_t  first = 1;
  uint32_t total = Display_Width * Display_Height;

  for(;;)
  {
    osSemaphoreAcquire(semDetectReady, portMAX_DELAY);

    /* Step 1: RGB565 -> grayscale (green channel) */
    {
        uint16_t *src = (uint16_t *)Camera_Buffer;
        uint32_t i;
        for (i = 0; i < total; i++) {
            curr[i] = ((src[i] >> 5) & 0x3F) << 2;
        }
    }

    /* Step 2: frame diff -> overlay red on Display_Buffer */
    if (!first) {
        uint32_t motion_px = 0;
        uint16_t *dst = (uint16_t *)Display_Buffer;
        uint32_t i;
        for (i = 0; i < total; i++) {
            int16_t diff = (int16_t)curr[i] - (int16_t)prev[i];
            if (diff < 0) diff = -diff;
            if (diff > MOTION_THRESHOLD) {
                motion_px++;
                dst[i] = 0xF800;
            }
        }
        float ratio = (float)motion_px / (float)total;
        if (ratio > MOTION_RATIO) {
            printf("MOTION: %.1f%%\r\n", ratio * 100.0f);
        }
        if (ratio > SAVE_RATIO) {
            memcpy((void *)SaveGray_Buffer, curr, GRAY_BYTES);
            osSemaphoreRelease(semSaveTrigger);
        }
    }
    first = 0;

    /* Step 3: swap */
    {
        uint8_t *tmp = prev;
        prev = curr;
        curr = tmp;
    }

    osSemaphoreRelease(semFrameReady);
  }
  /* USER CODE END StartDetectTask */
}

/* USER CODE BEGIN Header_StartDisplayTask */
/**
* @brief Function implementing the displayTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartDisplayTask */
void StartDisplayTask(void *argument)
{
  /* USER CODE BEGIN StartDisplayTask */
  char buf[16];
  for(;;)
  {
    osSemaphoreAcquire(semFrameReady, portMAX_DELAY);
    LCD_CopyBuffer(0, 0, Display_Width, Display_Height,
                   (uint16_t *)Display_Buffer);
    sprintf(buf, "FPS:%d", OV2640_FPS);
    LCD_SetColor(LCD_RED);
    LCD_DisplayString(10, 10, buf);
  }
  /* USER CODE END StartDisplayTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

void StartSdTask(void *argument)
{
    printf("sdTask ready\r\n");
    char fname[32];
    uint32_t count = 1;
    uint32_t w = Display_Width, h = Display_Height;

    for(;;)
    {
        osSemaphoreAcquire(semSaveTrigger, portMAX_DELAY);
        {
            static uint32_t last_save = 0;
            uint32_t now = HAL_GetTick();
            if (now - last_save < 2000) continue;
            last_save = now;
        }

        OV2640_DCMI_Stop();
        __HAL_DMA_DISABLE(&hdma_dcmi);
        osDelay(50);

        /* Build header on stack, keep pixel data in SaveGray_Buffer */
        uint32_t rs=(w+3)&~3, is=rs*h, hb=14+40+1024, fsz=hb+is;
        uint8_t hdr[1078]={0};
        hdr[0]='B';hdr[1]='M';*(uint32_t*)(hdr+2)=fsz;*(uint32_t*)(hdr+10)=hb;
        *(uint32_t*)(hdr+14)=40;*(uint32_t*)(hdr+18)=w;*(uint32_t*)(hdr+22)=-(int32_t)h;
        *(uint16_t*)(hdr+26)=1;*(uint16_t*)(hdr+28)=8;*(uint32_t*)(hdr+34)=is;
        for(uint32_t i=0;i<256;i++){hdr[54+i*4]=hdr[55+i*4]=hdr[56+i*4]=(uint8_t)i;}

        uint8_t *px=(uint8_t*)SaveGray_Buffer;
        SCB_CleanDCache_by_Addr((uint32_t*)px,w*h);

        sprintf(fname,"I%03u.bmp",(unsigned)(count++));
        FIL fil; UINT bw; FRESULT fr;
        f_unlink(fname);
        fr=f_open(&fil,fname,FA_CREATE_ALWAYS|FA_WRITE);
        if(!fr){f_write(&fil,hdr,hb,&bw);f_close(&fil);}
        if(!fr){
            fr=f_open(&fil,fname,FA_OPEN_APPEND|FA_WRITE);
            if(!fr){f_write(&fil,px,w*h,&bw);f_close(&fil);}
        }
        while(BSP_SD_GetCardState(0)!=0)osDelay(1);
        printf("%s %d\r\n",fr?"FAIL":"OK",(int)fr);

        OV2640_DMA_Transmit_Continuous(Camera_Buffer, OV2640_BufferSize);
    }
}

/* USER CODE END Application */

