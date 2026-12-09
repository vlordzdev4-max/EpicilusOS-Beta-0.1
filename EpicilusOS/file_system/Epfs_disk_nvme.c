#include "epfs_disk_nvme.h"
#include "../drivers/Disk/M2_NVMe/M2_NVME_Driver.h"   /* duzeltildi: '../../../' -> '../' (file_system/ altinda) */

static int nvme_oku_adaptor(int hedef, uint64_t lba, uint32_t sektor_sayisi, void* tampon) {
    return nvme_sektor_oku(hedef, lba, sektor_sayisi, tampon);
}

static int nvme_yaz_adaptor(int hedef, uint64_t lba, uint32_t sektor_sayisi, const void* tampon) {
    return nvme_sektor_yaz(hedef, lba, sektor_sayisi, tampon);
}

epfs_disk_arayuzu_t epfs_disk_nvme_olustur(int controller_no) {
    epfs_disk_arayuzu_t arayuz;
    arayuz.oku           = nvme_oku_adaptor;
    arayuz.yaz           = nvme_yaz_adaptor;
    arayuz.hedef         = controller_no;
    arayuz.sektor_boyutu = NVME_SEKTOR_BOYUTU;
    return arayuz;
}

