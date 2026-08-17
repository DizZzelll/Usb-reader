#include "usb.h"
#include "main.h"
#include "user.h"

#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "queue.h"
#include "semphr.h"


/**
 * @brief инициализация usb3320c
 * 
 */
void usb_init(void){
    HAL_GPIO_WritePin(rst_ulpi_GPIO_Port, rst_ulpi_Pin, GPIO_PIN_RESET);
    osDelay(1);
    HAL_GPIO_WritePin(rst_ulpi_GPIO_Port, rst_ulpi_Pin, GPIO_PIN_SET);
    //HAL_GPIO_WritePin(enable_ulpi_GPIO_Port, enable_ulpi_Pin, GPIO_PIN_SET);
    // Из раздела 5.5.4: после RESETB нужно время для блокировки PLL
    osDelay(10); // Обычно 1-10 мс достаточно
}
/**
 * @brief считать состояние входа usb_fault
 * 
 * @return int 0 - 0v, 1 - 3.3v
 */
int get_usb_fault(void){
    int result = GPIO_PIN_RESET;
    result = HAL_GPIO_ReadPin(usb_fault_GPIO_Port, usb_fault_Pin);
    return result;
}