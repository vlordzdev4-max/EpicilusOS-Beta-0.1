#ifndef epfs_DISK_NVME_H
#define epfs_DISK_NVME_H

#include "epfs.h"   /* duzeltildi: '../epfs_disk.h' -> 'epfs_disk.h' (ayni klasorde) */

/* nvme_sektor_oku/yaz'i epfs'in genel disk arayuzune baglayan adaptor.
   controller_no: nvme_cihaz_bilgi_al ile alinan controller_no degeri. */
epfs_disk_arayuzu_t epfs_disk_nvme_olustur(int controller_no);

#endif

