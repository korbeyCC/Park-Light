# STM32H7 FreeRTOS DCMI2LCD 项目

## 项目概述
基于STM32H743微控制器的实时图像采集与显示系统，集成FreeRTOS操作系统。

## 主要功能
- OV7725摄像头图像采集（通过DCMI + DMA）
- ST7735 LCD显示屏图像显示
- FreeRTOS多任务管理
- HAL库驱动架构

## 项目结构
├── Core/ # 核心系统文件
├── Drivers/BSP/ # 板级支持包
│ ├── Camera/ # OV7725摄像头驱动
│ └── ST7735/ # LCD显示驱动
├── Middlewares/ # FreeRTOS中间件
└── MDK-ARM/ # Keil MDK项目文件

## 开发环境
- MCU: STM32H743
- IDE: Keil MDK-ARM / EIDE
- RTOS: FreeRTOS
- 编译器: Arm Compiler 6

## 分支说明
- [main](file://d:\YEYY4\Desktop\毕业设计\MiniSTM32H7xx-master\SDK\HAL\STM32H743\12.2-MYTEST-Base%20by%20DCMI2LCD-after%20FreeRtos\Core\Src\main.c#L70-L121): 主分支，稳定版本
- `250913-尝试移植`: FreeRTOS移植开发分支
- `feature/next-development`: 下一阶段功能开发

## 快速开始
1. 克隆仓库
2. 使用Keil MDK或EIDE导入项目
3. 连接STM32H743开发板
4. 编译并下载程序

# 主要分支结构
main                    # 稳定版本
├── develop            # 开发主分支
├── feature/*          # 功能开发分支
├── bugfix/*           # 问题修复分支
└── release/*          # 发布准备分支
