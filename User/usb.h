#ifndef USB_H
#define USB_H
/*
при конфигурации USBHOST MSC c FreeRTOS создается поток:
USBH_Process
*/
#ifdef __cplusplus
extern "C" {
#endif
void usb_init(void);
int get_usb_fault(void);
#ifdef __cplusplus
}
#endif

#endif