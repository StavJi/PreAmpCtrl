/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LED_CH4_Pin GPIO_PIN_1
#define LED_CH4_GPIO_Port GPIOA
#define ENC1_BUTTON_Pin GPIO_PIN_2
#define ENC1_BUTTON_GPIO_Port GPIOA
#define ENC1_BUTTON_EXTI_IRQn EXTI2_IRQn
#define LED_CH3_Pin GPIO_PIN_3
#define LED_CH3_GPIO_Port GPIOA
#define LED_CH2_Pin GPIO_PIN_4
#define LED_CH2_GPIO_Port GPIOA
#define LED_CH1_Pin GPIO_PIN_5
#define LED_CH1_GPIO_Port GPIOA
#define ENC1_A_Pin GPIO_PIN_6
#define ENC1_A_GPIO_Port GPIOA
#define ENC1_B_Pin GPIO_PIN_7
#define ENC1_B_GPIO_Port GPIOA
#define PWR_BUTTON_Pin GPIO_PIN_0
#define PWR_BUTTON_GPIO_Port GPIOB
#define PWR_BUTTON_EXTI_IRQn EXTI0_IRQn
#define PWR_LED_Pin GPIO_PIN_1
#define PWR_LED_GPIO_Port GPIOB
#define IR_CONTROL_Pin GPIO_PIN_10
#define IR_CONTROL_GPIO_Port GPIOB
#define IR_CONTROL_EXTI_IRQn EXTI15_10_IRQn
#define ENC2_BUTTON_Pin GPIO_PIN_11
#define ENC2_BUTTON_GPIO_Port GPIOB
#define ENC2_BUTTON_EXTI_IRQn EXTI15_10_IRQn
#define EEP_NSS_Pin GPIO_PIN_12
#define EEP_NSS_GPIO_Port GPIOB
#define EEP_SCK_Pin GPIO_PIN_13
#define EEP_SCK_GPIO_Port GPIOB
#define EEP_MISO_Pin GPIO_PIN_14
#define EEP_MISO_GPIO_Port GPIOB
#define EEP_MOSI_Pin GPIO_PIN_15
#define EEP_MOSI_GPIO_Port GPIOB
#define REMOTE_OUT_Pin GPIO_PIN_8
#define REMOTE_OUT_GPIO_Port GPIOA
#define TX_Pin GPIO_PIN_9
#define TX_GPIO_Port GPIOA
#define RX_Pin GPIO_PIN_10
#define RX_GPIO_Port GPIOA
#define STROBE_Pin GPIO_PIN_11
#define STROBE_GPIO_Port GPIOA
#define SCL_Pin GPIO_PIN_3
#define SCL_GPIO_Port GPIOB
#define DATA_Pin GPIO_PIN_5
#define DATA_GPIO_Port GPIOB
#define ENC2_B_Pin GPIO_PIN_6
#define ENC2_B_GPIO_Port GPIOB
#define ENC2_A_Pin GPIO_PIN_7
#define ENC2_A_GPIO_Port GPIOB
#define PSU_ON_Pin GPIO_PIN_8
#define PSU_ON_GPIO_Port GPIOB
#define REMOTE_IN_Pin GPIO_PIN_9
#define REMOTE_IN_GPIO_Port GPIOB
#define REMOTE_IN_EXTI_IRQn EXTI9_5_IRQn

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
