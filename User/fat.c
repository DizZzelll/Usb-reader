#include "user.h"
#include "fat.h"
#include "fatfs.h"

#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "queue.h"
#include "semphr.h"

extern osThreadId_t FatTaskHandle;

FATFS fs;

void ListFilesSimple(void);

void Notify_FatTask(void){
    xTaskNotify(FatTaskHandle, 1, eSetValueWithOverwrite);
}

void FatTask_func(void *argument)
{
    FRESULT res;
    uint32_t notification;
    
    for(;;)
    {
        /* Ждем уведомления о готовности USB */
        xTaskNotifyWait(0, 0, &notification, portMAX_DELAY);
        
        printf("Mounting USB...\r\n");
        
        /* Монтируем */
        res = f_mount(&fs, USBHPath, 1);
        if(res != FR_OK)
        {
            printf("Mount error: %d\r\n", res);
            continue;
        }
        
        /* Простой список файлов */
        ListFilesSimple();
        
        /* Размонтируем */
        f_mount(NULL, "0:/", 0);
        printf("Done\r\n");
    }
}

/* Максимально простой список файлов */
void ListFilesSimple(void)
{
    DIR dir;
    FILINFO fno;
    
    if(f_opendir(&dir, "0:/") != FR_OK)
        return;
    
    printf("Files:\r\n");
    while(f_readdir(&dir, &fno) == FR_OK && fno.fname[0] != 0)
    {
        printf("- %s\r\n", fno.fname);
    }
    
    f_closedir(&dir);
}