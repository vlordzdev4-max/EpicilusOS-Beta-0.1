#include "keyboard_driver.h"
#include <ntddk.h>
#include <wdf.h>
#include <hidclass.h>

// Sürücü açılış ve yapılandırma fonksiyonu prototipleri
DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD KmdfKeyboardDeviceAdd;

#pragma code_seg("INIT")
NTSTATUS DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath
)
{
    NTSTATUS status;
    WDF_DRIVER_CONFIG config;

    KdPrint(("NovaSystem: USB Klavye Sürücüsü Yükleniyor...\n"));

    // Sürücü yapılandırma yapısını sıfırla
    WDF_DRIVER_CONFIG_INIT(&config, KmdfKeyboardDeviceAdd);

    // WDF Sürücü nesnesini oluştur
    status = WdfDriverCreate(
        DriverObject,
        RegistryPath,
        WDF_NO_PAGED_LOOKASIDE,
        &config,
        WDF_NO_HANDLE
    );

    if (!NT_SUCCESS(status)) {
        KdPrint(("NovaSystem: WdfDriverCreate başarısız oldu, Status: 0x%x\n", status));
    }

    return status;
}
#pragma code_seg()

NTSTATUS KmdfKeyboardDeviceAdd(
    _In_ WDFDRIVER Driver,
    _Inout_ PWDFDEVICE_INIT DeviceInit
)
{
    NTSTATUS status;
    WDFDEVICE device;

    UNREFERENCED_PARAMETER(Driver);

    KdPrint(("NovaSystem: Yeni USB Klavye Cihazı Tespit Edildi, Aygıt Ekleniyor...\n"));

    // Cihaz nesnesini sisteme kaydet
    status = WdfDeviceCreate(&DeviceInit, WDF_NO_OBJECT_ATTRIBUTES, &device);
    
    if (!NT_SUCCESS(status)) {
        KdPrint(("NovaSystem: WdfDeviceCreate başarısız, Status: 0x%x\n", status));
        return status;
    }

    // Gerçek bir sürücüde burada USB kuyrukları (I/O Queues) ve HID Interrupt endpoint okumaları ayarlanır.
    KdPrint(("NovaSystem: Klavye Aygıtı Başarıyla Başlatıldı.\n"));

    return STATUS_SUCCESS;
}

