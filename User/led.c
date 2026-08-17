#include "main.h"
#include "cmsis_os.h"
#include "user.h"
#include "usb.h"

int res_usb_fault = -1;

void LedTask_func(void *argument){

    while(1){
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        HAL_GPIO_TogglePin(vd3_GPIO_Port, vd3_Pin);
        int res = get_usb_fault();
        if(res_usb_fault != res){
            printf("usb fault pin level: %d\n", res);
            res_usb_fault = res;
        }
    }
}