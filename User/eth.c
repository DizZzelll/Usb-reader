#include "eth.h"
#include "main.h"

#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "queue.h"
#include "semphr.h"
/**
 * @brief инициализация ksz8041 (страница даташита 53)
 * 
 */
void phy_init(void){
      /*
      KSZ8041 1310 nm set Default:
      MII (default) -> EthPHY_ADress = 00001
      DUPLEX mode = FUL_DUPLEX
      ISOLATE mode = Disable
      SPEED mode = 100 Mbps
      Enable Auto-Negotiation
      RESET - >10 ms on PowerON
      */

    HAL_GPIO_WritePin(rst_ksz_GPIO_Port, rst_ksz_Pin,  GPIO_PIN_RESET);
    osDelay(15);
    HAL_GPIO_WritePin(rst_ksz_GPIO_Port, rst_ksz_Pin,  GPIO_PIN_SET);
    osDelay(1);
}