#ifndef USB_DRIVER_H
#define USB_DRIVER_H

#include <stddef.h>
#include <stdint.h>

#define USB_SUCCESS 0
#define USB_ERROR -1

// Cihaz veri yapısı (Örnek tanım)
typedef struct {
    uint32_t device_id;
    uint8_t address;
} usb_device_t;

// Sürücü Fonksiyon Prototipleri
int usb_driver_init(void);
int usb_device_connect(usb_device_t *dev);
int usb_transfer_sync(usb_device_t *dev, uint8_t endpoint, uint8_t *buffer, uint32_t length, uint8_t type);
void usb_driver_shutdown(void);

#endif // USB_DRIVER_H

