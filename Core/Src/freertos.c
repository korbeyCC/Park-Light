/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : freertos.c
 * Description        : Code for freertos applications
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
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
#include "gpio.h"
#include "lcd.h"    //屏幕相关
#include "camera.h" //相机相关
#include "dcmi.h"   //DCMI相关
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "st7735.h" //LCD相关
#include <stdio.h>
#include <string.h>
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

// 相机相关变量
volatile uint8_t DCMI_FrameIsReady = 0; // 帧就绪标志
// 完全模拟裸机环境，使用最简单的缓冲区定义
static uint16_t pic[160][120]; // FRAMESIZE_QQVGA: 160宽 x 128高

static uint16_t FrameWidth  = 160; // 帧宽度
static uint16_t FrameHeight = 120; // 帧高度
static uint32_t Camera_FPS  = 0;   // 相机FPS
static uint32_t fps_counter = 0;   // FPS计数器
static uint32_t last_tick   = 0;   // 上次更新时间

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
    .name       = "defaultTask",
    .stack_size = 128 * 4,
    .priority   = (osPriority_t)osPriorityNormal,
};

/* Definitions for lcdDisplayTask */
osThreadId_t lcdDisplayTaskHandle;
const osThreadAttr_t lcdDisplayTask_attributes = {
    .name       = "lcdDisplayTask",
    .stack_size = 256 * 4,
    .priority   = (osPriority_t)osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void LED_Blink(uint8_t times, uint32_t delay_ms);
void StartLcdDisplayTask(void *argument);
void HAL_DCMI_FrameEventCallback(DCMI_HandleTypeDef *hdcmi);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
 * @brief  FreeRTOS initialization
 * @param  None
 * @retval None
 */
void MX_FREERTOS_Init(void)
{
    /* USER CODE BEGIN Init */

    /* USER CODE END Init */

    /* USER CODE BEGIN RTOS_MUTEX */
    /* add mutexes, ... */
    /* USER CODE END RTOS_MUTEX */

    /* USER CODE BEGIN RTOS_SEMAPHORES */
    /* add semaphores, ... */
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

    /* USER CODE BEGIN RTOS_THREADS */
    /* creation of lcdDisplayTask */
    lcdDisplayTaskHandle = osThreadNew(StartLcdDisplayTask, NULL, &lcdDisplayTask_attributes);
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
    /* Infinite loop */
    for (;;) {
        // 系统监控LED，低频闪烁表示系统正常运行
        HAL_GPIO_TogglePin(PE3_GPIO_Port, PE3_Pin);
        osDelay(2000); // 2秒间隔，区别于相机任务的快速闪烁
    }
    /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/**
 * @brief LED闪烁函数
 * @param times 闪烁次数
 * @param delay_ms 每次闪烁延时(毫秒)
 */
void LED_Blink(uint8_t times, uint32_t delay_ms)
{
    for (uint8_t i = 0; i < times; i++) {
        HAL_GPIO_TogglePin(PE3_GPIO_Port, PE3_Pin);
        osDelay(delay_ms);
        HAL_GPIO_TogglePin(PE3_GPIO_Port, PE3_Pin);
        osDelay(delay_ms);
    }
}

/**
 * @brief DCMI帧事件回调函数
 * @param hdcmi DCMI句柄
 */
void HAL_DCMI_FrameEventCallback(DCMI_HandleTypeDef *hdcmi)
{
    DCMI_FrameIsReady = 1;
    fps_counter++;
    // 移除所有缓存操作，完全模拟裸机环境
}

/**
 * @brief LCD显示任务函数
 * @param argument 任务参数(未使用)
 */
void StartLcdDisplayTask(void *argument)
{
    uint8_t text[50];
    uint32_t current_tick;

    /* 等待系统稳定 */
    osDelay(100);

    /* 初始化LCD */
    LCD_Test();

    /* 显示初始信息 */
    sprintf((char *)&text, "Camera Init...");
    LCD_ShowString(0, 58, ST7735Ctx.Width, 16, 16, text);

/* 初始化相机 */
#ifdef TFT96
    Camera_Init_Device(&hi2c1, FRAMESIZE_QQVGA);
#elif TFT18
    Camera_Init_Device(&hi2c1, FRAMESIZE_QQVGA2);
#endif

    /* 清除初始化信息 */
    ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 58, ST7735Ctx.Width, 16, BLACK);

    /* 等待按键按下启动相机 */
    while (HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin) == GPIO_PIN_RESET) {
        sprintf((char *)&text, "Camera id:0x%x   ", hcamera.device_id);
        LCD_ShowString(0, 58, ST7735Ctx.Width, 16, 12, text);

        LED_Blink(3, 50); // 减少闪烁次数和时间

        sprintf((char *)&text, "LongPress K1 to Run");
        LCD_ShowString(0, 58, ST7735Ctx.Width, 16, 12, text);

        LED_Blink(3, 50);
        osDelay(50); // 减少等待时间
    }

    /* 启动DCMI连续采集 - 使用最简单的方式 */
    HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_CONTINUOUS, (uint32_t)pic, FrameWidth * FrameHeight / 2);

    last_tick = HAL_GetTick();

    /* 无限循环 */
    for (;;) {
        /* 检查是否有新帧就绪 */
        if (DCMI_FrameIsReady) {
            /* 立即清除标志，避免重复处理 */
            DCMI_FrameIsReady = 0;

            // 移除所有缓存操作，完全模拟裸机环境

/* 显示图像到LCD - 使用最简单的缓冲区访问 */
#ifdef TFT96
            /* 使用简单的数组索引 */
            ST7735_FillRGBRect(&st7735_pObj, 0, 0, (uint8_t *)&pic[20][0], ST7735Ctx.Width, 80);
#elif TFT18
            /* 使用简单的数组索引 */
            ST7735_FillRGBRect(&st7735_pObj, 0, 0, (uint8_t *)&pic[0][0], ST7735Ctx.Width, ST7735Ctx.Height);
#endif

            /* 计算并显示FPS */
            current_tick = HAL_GetTick();
            if (current_tick - last_tick >= 1000) {
                Camera_FPS  = fps_counter;
                fps_counter = 0;
                last_tick   = current_tick;
            }

            sprintf((char *)&text, "%uFPS", Camera_FPS);
            LCD_ShowString(5, 5, 60, 16, 12, text);

            /* LED指示 - 减少闪烁频率 */
            HAL_GPIO_TogglePin(PE3_GPIO_Port, PE3_Pin);
        } else {
            /* 没有新帧时，较长延时让出CPU */
            osDelay(5);
        }
    }
}

/* USER CODE END Application */
