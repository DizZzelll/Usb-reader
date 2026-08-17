/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"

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
#define vd3_Pin GPIO_PIN_4
#define vd3_GPIO_Port GPIOE
#define ETH_RX_ER_iso_Pin GPIO_PIN_10
#define ETH_RX_ER_iso_GPIO_Port GPIOI
#define enable_ulpi_Pin GPIO_PIN_0
#define enable_ulpi_GPIO_Port GPIOF
#define rst_ulpi_Pin GPIO_PIN_2
#define rst_ulpi_GPIO_Port GPIOF
#define rst_ksz_Pin GPIO_PIN_4
#define rst_ksz_GPIO_Port GPIOF
#define usb_fault_Pin GPIO_PIN_6
#define usb_fault_GPIO_Port GPIOF
#define ETH_CRS_config1_Pin GPIO_PIN_0
#define ETH_CRS_config1_GPIO_Port GPIOA
#define ETH_COL_config0_Pin GPIO_PIN_3
#define ETH_COL_config0_GPIO_Port GPIOH
#define ETH_RX_DV_config2_Pin GPIO_PIN_7
#define ETH_RX_DV_config2_GPIO_Port GPIOA
#define ETH_RXD0_duplex_Pin GPIO_PIN_4
#define ETH_RXD0_duplex_GPIO_Port GPIOC
#define ETH_RXD1_phyad2_Pin GPIO_PIN_5
#define ETH_RXD1_phyad2_GPIO_Port GPIOC
#define ETH_RXD2_phyad1_Pin GPIO_PIN_6
#define ETH_RXD2_phyad1_GPIO_Port GPIOH
#define ETH_RXD3_phyad0_Pin GPIO_PIN_7
#define ETH_RXD3_phyad0_GPIO_Port GPIOH
#define usb_osc_Pin GPIO_PIN_8
#define usb_osc_GPIO_Port GPIOA

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
