#ifndef M2_NVME_DRIVER_H
#define M2_NVME_DRIVER_H

#include <stdint.h>

/* ============================================================
   NVMe M.2 Surucusu - EpicilusOS
   NovaSystem Engineering

   PCIe uzerinden NVMe 1.x spesifikasyonuna uygun minimal surucu.
   SATA AHCI surucu yapi/isimlendirme kurali aynen korundu.
   ============================================================ */

#define NVME_SEKTOR_BOYUTU          512
#define NVME_MAX_CONTROLLER         4
#define NVME_MAX_NAMESPACE          16

/* Hata kodlari - SATA surucu ile tutarli */
#define NVME_SUCCESS                0
#define NVME_ERR_NOT_FOUND         -1
#define NVME_ERR_NO_DEVICE         -2
#define NVME_ERR_TIMEOUT           -3
#define NVME_ERR_INVALID           -4
#define NVME_ERR_IO                -5
#define NVME_ERR_INIT              -6

/* NVMe Admin komut kodu sabitleri */
#define NVME_ADMIN_DELETE_SQ        0x00
#define NVME_ADMIN_CREATE_SQ        0x01
#define NVME_ADMIN_DELETE_CQ        0x04
#define NVME_ADMIN_CREATE_CQ        0x05
#define NVME_ADMIN_IDENTIFY         0x06
#define NVME_ADMIN_SET_FEATURES     0x09
#define NVME_ADMIN_GET_FEATURES     0x0A

/* NVMe I/O komut kodu sabitleri */
#define NVME_IO_FLUSH               0x00
#define NVME_IO_WRITE               0x01
#define NVME_IO_READ                0x02

/* Kuyruk boyutlari (ikinin katlaRI olmali, max 4096) */
#define NVME_ADMIN_QUEUE_BOYUTU     64
#define NVME_IO_QUEUE_BOYUTU        256

/* ---- PCIe yapilandirma uzay yapilari ---- */

typedef struct {
    uint64_t kap;           /* Controller Capabilities */
    uint32_t surum;         /* Version */
    uint32_t intms;         /* Interrupt Mask Set */
    uint32_t intmc;         /* Interrupt Mask Clear */
    uint32_t cc;            /* Controller Configuration */
    uint32_t yedek1;
    uint32_t csts;          /* Controller Status */
    uint32_t nssr;          /* Subsystem Reset */
    uint32_t aqa;           /* Admin Queue Attributes */
    uint64_t asq;           /* Admin Submission Queue Base Address */
    uint64_t acq;           /* Admin Completion Queue Base Address */
} __attribute__((packed)) nvme_bar0_t;

/* ---- Kuyruk girisi yapilari ---- */

typedef struct {
    uint32_t cdw0;          /* Command Dword 0 (Opcode, FUSE, CID) */
    uint32_t nsid;          /* Namespace ID */
    uint64_t yedek;
    uint64_t mptr;          /* Metadata Pointer */
    uint64_t prp1;          /* Physical Region Page 1 */
    uint64_t prp2;          /* Physical Region Page 2 */
    uint32_t cdw10;
    uint32_t cdw11;
    uint32_t cdw12;
    uint32_t cdw13;
    uint32_t cdw14;
    uint32_t cdw15;
} __attribute__((packed)) nvme_submission_entry_t;

typedef struct {
    uint32_t dw0;           /* Komuta ozgu sonuc */
    uint32_t dw1;
    uint16_t sq_head;       /* SQ Head Pointer */
    uint16_t sq_id;         /* SQ Identifier */
    uint16_t cid;           /* Command Identifier */
    uint16_t status;        /* Status Field */
} __attribute__((packed)) nvme_completion_entry_t;

/* ---- Identify yapilari ---- */

typedef struct {
    uint16_t vid;           /* PCI Vendor ID */
    uint16_t ssvid;
    char     seri[20];
    char     model[40];
    char     firmware[8];
    uint8_t  yedek1[192];
    uint64_t tnvmcap[2];    /* Total NVM Capacity (bayt) */
    uint8_t  yedek2[272];
    uint32_t nn;            /* Number of Namespaces */
    uint8_t  yedek3[4016];
} __attribute__((packed)) nvme_identify_ctrl_t;

typedef struct {
    uint64_t nsze;          /* Namespace Size (sektor sayisi) */
    uint64_t ncap;          /* Namespace Capacity */
    uint64_t nuse;          /* Namespace Utilization */
    uint8_t  nsfeat;
    uint8_t  nlbaf;         /* Number of LBA Formats - 1 */
    uint8_t  flbas;         /* Formatted LBA Size */
    uint8_t  yedek[4089];
} __attribute__((packed)) nvme_identify_ns_t;

/* ---- Controller ve cihaz bilgi yapilari ---- */

typedef struct {
    uint64_t* adresler;     /* submission queue girdileri */
    uint32_t  boyut;
    uint32_t  kuyruk_no;
    uint16_t  kuyruck_id;
    uint16_t  kuyruk_bas;
    volatile uint32_t* kapi_zili;  /* doorbell register */
} nvme_sq_t;

typedef struct {
    volatile nvme_completion_entry_t* adresler;
    uint32_t  boyut;
    uint32_t  kuyruk_no;
    uint16_t  kuyruk_bas;
    uint8_t   faz;          /* Phase bit - tamamlama takibi */
    volatile uint32_t* kapi_zili;
} nvme_cq_t;

typedef struct {
    volatile nvme_bar0_t* bar0;
    nvme_sq_t  admin_sq;
    nvme_cq_t  admin_cq;
    nvme_sq_t  io_sq;
    nvme_cq_t  io_cq;
    uint32_t   db_stride;   /* Doorbell stride (2^(2+DSTRD)) */
    uint32_t   namespace_sayisi;
    uint64_t   namespace_kapasitesi[NVME_MAX_NAMESPACE]; /* sektor cinsinden */
    char       model[41];
    char       seri[21];
    char       firmware[9];
    uint8_t    aktif;
} nvme_controller_t;

typedef struct {
    int      controller_no;
    uint32_t namespace_id;
    uint64_t kapasite_sektor;
    uint32_t sektor_boyutu;
    char     model[41];
    char     seri[21];
    char     firmware[9];
} nvme_cihaz_bilgi_t;

/* ---- Genel API ---- */

int  nvme_surucu_baslat(void);
void nvme_surucu_kapat(void);

int  nvme_cihaz_sayisi(void);
int  nvme_cihaz_bilgi_al(int indeks, nvme_cihaz_bilgi_t* bilgi);

int  nvme_sektor_oku(int controller_no, uint64_t lba, uint32_t sektor_sayisi, void* tampon);
int  nvme_sektor_yaz(int controller_no, uint64_t lba, uint32_t sektor_sayisi, const void* tampon);

#endif

