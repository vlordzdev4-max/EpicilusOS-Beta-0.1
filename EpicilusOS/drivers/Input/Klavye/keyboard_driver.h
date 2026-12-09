#ifndef KEYBOARD_DRIVER_H
#define KEYBOARD_DRIVER_H

#include <ntddk.h>
#include <wdf.h>
#include <hidclass.h>

// Sürücü giriş ve cihaz ekleme prototipleri (.c dosyasıyla eşleşir)
DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD KmdfKeyboardDeviceAdd;

#endif //KEYBOARD_DRIVER_H

