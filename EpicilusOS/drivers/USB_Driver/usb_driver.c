#include "usb_driver.h"
#include <stdint.h>
#include <stddef.h>

/*
 * EpicilusOS xHCI USB Driver
 *
 * Katman:
 *
 * PCI
 *  ↓
 * xHCI
 *  ↓
 * USB Core
 *  ↓
 * HID
 *  ↓
 * Keyboard / Mouse
 *
 * Bu dosya xHCI host-controller temelini sağlar.
 *
 * Kernel'e bağlanması gerekenler:
 *   - PCI config access
 *   - physical memory allocation
 *   - MMIO mapping
 *   - DMA memory allocation
 *   - interrupt registration
 *   - timeout/timer
 */

#define USB_SUCCESS             0
#define USB_ERROR              -1
#define USB_TIMEOUT            -2
#define USB_NOT_SUPPORTED      -3
#define USB_NO_MEMORY          -4

#define XHCI_CAPLENGTH_OFFSET   0x00
#define XHCI_HCSPARAMS1_OFFSET  0x04
#define XHCI_HCSPARAMS2_OFFSET  0x08
#define XHCI_HCSPARAMS3_OFFSET  0x0C
#define XHCI_HCCPARAMS1_OFFSET  0x10
#define XHCI_DBOFF_OFFSET       0x14
#define XHCI_RTSOFF_OFFSET      0x18

#define XHCI_USBCMD              0x00
#define XHCI_USBSTS              0x04
#define XHCI_PAGESIZE            0x08
#define XHCI_DNCTRL              0x14
#define XHCI_CRCR                0x18
#define XHCI_DCBAAP              0x30
#define XHCI_CONFIG              0x38

#define XHCI_CMD_RUN             (1u << 0)
#define XHCI_CMD_RESET           (1u << 1)
#define XHCI_CMD_INTE            (1u << 2)

#define XHCI_STS_HCH             (1u << 0)
#define XHCI_STS_CNR             (1u << 11)

#define XHCI_MAX_PORTS           255
#define XHCI_MAX_SLOTS           256
#define XHCI_RING_SIZE           256

#define XHCI_TRB_CYCLE           (1u << 0)

#define XHCI_TRB_TYPE_SHIFT      10
#define XHCI_TRB_TYPE_MASK       (0x3Fu << XHCI_TRB_TYPE_SHIFT)

#define XHCI_TRB_NORMAL          1
#define XHCI_TRB_SETUP_STAGE     2
#define XHCI_TRB_DATA_STAGE      3
#define XHCI_TRB_STATUS_STAGE    4
#define XHCI_TRB_LINK             6
#define XHCI_TRB_ENABLE_SLOT      9
#define XHCI_TRB_ADDRESS_DEVICE  11
#define XHCI_TRB_CONFIGURE_EP    12
#define XHCI_TRB_NO_OP           23

typedef struct
{
    volatile uint32_t cap_length;
    volatile uint32_t hcs_params1;
    volatile uint32_t hcs_params2;
    volatile uint32_t hcs_params3;
    volatile uint32_t hcc_params1;
    volatile uint32_t dboff;
    volatile uint32_t rtsoff;
} xhci_cap_regs_t;

typedef struct
{
    volatile uint32_t usbcmd;
    volatile uint32_t usbsts;
    volatile uint32_t pagesize;
    volatile uint32_t reserved0[2];

    volatile uint32_t dnctrl;

    volatile uint64_t crcr;
    volatile uint32_t reserved1[4];

    volatile uint64_t dcbaap;

    volatile uint32_t config;
} xhci_op_regs_t;

typedef struct
{
    uint32_t parameter_lo;
    uint32_t parameter_hi;
    uint32_t status;
    uint32_t control;
} __attribute__((packed)) xhci_trb_t;

typedef struct
{
    xhci_trb_t *trbs;

    uint64_t physical_address;

    uint32_t enqueue;
    uint32_t dequeue;

    uint8_t cycle;
} xhci_ring_t;

typedef struct
{
    uint64_t physical_address;

    uint32_t port;
    uint32_t speed;

    uint8_t connected;
    uint8_t enabled;
    uint8_t addressed;

    uint8_t slot_id;
} xhci_port_t;

typedef struct
{
    void *mmio_base;

    xhci_cap_regs_t *cap;
    xhci_op_regs_t *op;

    volatile uint32_t *doorbells;
    volatile uint32_t *runtime;

    uint32_t cap_length;
    uint32_t max_slots;
    uint32_t max_ports;

    uint32_t page_size;

    uint64_t dcbaa_phys;
    uint64_t *dcbaa;

    xhci_ring_t command_ring;

    xhci_port_t ports[XHCI_MAX_PORTS];

    uint8_t initialized;
} xhci_controller_t;

static xhci_controller_t g_xhci;

/*
 * Kernel API
 */

extern uint32_t pci_find_xhci_controller(void);

extern uint64_t pci_get_bar0(uint32_t device);

extern void *pci_map_mmio(uint64_t physical_address,
                          uint64_t size);

extern void *dma_alloc(uint64_t size,
                       uint64_t alignment,
                       uint64_t *physical_address);

extern void dma_free(void *virtual_address,
                     uint64_t size);

extern void kernel_print(const char *message);

extern void kernel_print_hex(uint64_t value);

extern int timer_wait_ms(uint32_t milliseconds);

/*
 * MMIO helpers
 */

static inline uint32_t mmio_read32(volatile uint32_t *address)
{
    return *address;
}

static inline void mmio_write32(volatile uint32_t *address,
                                uint32_t value)
{
    *address = value;
}

static inline uint64_t mmio_read64(volatile uint64_t *address)
{
    return *address;
}

static inline void mmio_write64(volatile uint64_t *address,
                                uint64_t value)
{
    *address = value;
}

/*
 * TRB helpers
 */

static void xhci_trb_clear(xhci_trb_t *trb)
{
    trb->parameter_lo = 0;
    trb->parameter_hi = 0;
    trb->status = 0;
    trb->control = 0;
}

static void xhci_trb_set_type(xhci_trb_t *trb,
                              uint32_t type)
{
    trb->control &= ~XHCI_TRB_TYPE_MASK;

    trb->control |=
        (type << XHCI_TRB_TYPE_SHIFT);
}

static void xhci_trb_set_cycle(xhci_trb_t *trb,
                               uint8_t cycle)
{
    if (cycle)
        trb->control |= XHCI_TRB_CYCLE;
    else
        trb->control &= ~XHCI_TRB_CYCLE;
}

/*
 * Command ring
 */

static int xhci_create_command_ring(void)
{
    uint64_t physical = 0;

    xhci_trb_t *ring =
        (xhci_trb_t *)dma_alloc(
            sizeof(xhci_trb_t) *
            XHCI_RING_SIZE,
            64,
            &physical
        );

    if (!ring)
    {
        kernel_print(
            "[xHCI] Command ring allocation failed\n"
        );

        return USB_NO_MEMORY;
    }

    for (uint32_t i = 0;
         i < XHCI_RING_SIZE;
         i++)
    {
        xhci_trb_clear(&ring[i]);
    }

    /*
     * Last TRB is a Link TRB.
     */

    xhci_trb_t *link =
        &ring[XHCI_RING_SIZE - 1];

    link->parameter_lo =
        (uint32_t)(physical & 0xFFFFFFFF);

    link->parameter_hi =
        (uint32_t)(physical >> 32);

    link->control =
        XHCI_TRB_LINK <<
        XHCI_TRB_TYPE_SHIFT;

    link->control |=
        XHCI_TRB_CYCLE;

    g_xhci.command_ring.trbs = ring;

    g_xhci.command_ring.physical_address =
        physical;

    g_xhci.command_ring.enqueue = 0;

    g_xhci.command_ring.dequeue = 0;

    g_xhci.command_ring.cycle = 1;

    /*
     * CRCR:
     *
     * bit 0 = RCS
     * bits 63:6 = command ring address
     */

    uint64_t crcr =
        physical | 1ULL;

    mmio_write64(
        &g_xhci.op->crcr,
        crcr
    );

    return USB_SUCCESS;
}

/*
 * Stop controller
 */

static int xhci_stop(void)
{
    uint32_t command =
        mmio_read32(&g_xhci.op->usbcmd);

    command &= ~XHCI_CMD_RUN;

    mmio_write32(
        &g_xhci.op->usbcmd,
        command
    );

    for (uint32_t i = 0;
         i < 100;
         i++)
    {
        uint32_t status =
            mmio_read32(
                &g_xhci.op->usbsts
            );

        if (status & XHCI_STS_HCH)
            return USB_SUCCESS;

        timer_wait_ms(1);
    }

    return USB_TIMEOUT;
}

/*
 * Controller reset
 */

static int xhci_reset(void)
{
    uint32_t command =
        mmio_read32(&g_xhci.op->usbcmd);

    command &= ~XHCI_CMD_RUN;

    mmio_write32(
        &g_xhci.op->usbcmd,
        command
    );

    for (uint32_t i = 0;
         i < 100;
         i++)
    {
        uint32_t status =
            mmio_read32(
                &g_xhci.op->usbsts
            );

        if (status & XHCI_STS_HCH)
            break;

        timer_wait_ms(1);
    }

    command =
        mmio_read32(&g_xhci.op->usbcmd);

    command |= XHCI_CMD_RESET;

    mmio_write32(
        &g_xhci.op->usbcmd,
        command
    );

    for (uint32_t i = 0;
         i < 100;
         i++)
    {
        command =
            mmio_read32(
                &g_xhci.op->usbcmd
            );

        uint32_t status =
            mmio_read32(
                &g_xhci.op->usbsts
            );

        if (!(command & XHCI_CMD_RESET) &&
            !(status & XHCI_STS_CNR))
        {
            return USB_SUCCESS;
        }

        timer_wait_ms(1);
    }

    return USB_TIMEOUT;
}

/*
 * Read controller capabilities
 */

static int xhci_read_capabilities(void)
{
    uint32_t params =
        g_xhci.cap->hcs_params1;

    /*
     * MaxSlots = bits 7:0
     */

    g_xhci.max_slots =
        params & 0xFF;

    /*
     * MaxPorts = bits 31:24
     */

    g_xhci.max_ports =
        (params >> 24) & 0xFF;

    if (g_xhci.max_ports >
        XHCI_MAX_PORTS)
    {
        g_xhci.max_ports =
            XHCI_MAX_PORTS;
    }

    g_xhci.cap_length =
        g_xhci.cap->cap_length & 0xFF;

    if (g_xhci.max_slots >
        XHCI_MAX_SLOTS)
    {
        g_xhci.max_slots =
            XHCI_MAX_SLOTS;
    }

    return USB_SUCCESS;
}

/*
 * Configure Device Context Base Address Array
 */

static int xhci_create_dcbaa(void)
{
    uint64_t physical = 0;

    g_xhci.dcbaa =
        (uint64_t *)dma_alloc(
            sizeof(uint64_t) *
            (g_xhci.max_slots + 1),
            64,
            &physical
        );

    if (!g_xhci.dcbaa)
        return USB_NO_MEMORY;

    for (uint32_t i = 0;
         i <= g_xhci.max_slots;
         i++)
    {
        g_xhci.dcbaa[i] = 0;
    }

    g_xhci.dcbaa_phys =
        physical;

    mmio_write64(
        &g_xhci.op->dcbaap,
        physical
    );

    return USB_SUCCESS;
}

/*
 * Configure MaxSlots
 */

static void xhci_configure_slots(void)
{
    uint32_t config =
        mmio_read32(
            &g_xhci.op->config
        );

    config &= ~0xFFu;

    config |=
        (g_xhci.max_slots & 0xFF);

    mmio_write32(
        &g_xhci.op->config,
        config
    );
}

/*
 * Start controller
 */

static int xhci_start(void)
{
    uint32_t status =
        mmio_read32(
            &g_xhci.op->usbsts
        );

    if (!(status & XHCI_STS_HCH))
    {
        return USB_SUCCESS;
    }

    uint32_t command =
        mmio_read32(
            &g_xhci.op->usbcmd
        );

    command |= XHCI_CMD_RUN;
    command |= XHCI_CMD_INTE;

    mmio_write32(
        &g_xhci.op->usbcmd,
        command
    );

    for (uint32_t i = 0;
         i < 100;
         i++)
    {
        status =
            mmio_read32(
                &g_xhci.op->usbsts
            );

        if (!(status & XHCI_STS_HCH))
            return USB_SUCCESS;

        timer_wait_ms(1);
    }

    return USB_TIMEOUT;
}

/*
 * Read USB ports
 */

static void xhci_scan_ports(void)
{
    /*
     * Operational register base + 0x400
     * is the first PORTSC register.
     *
     * Each port uses 0x10 bytes.
     */

    volatile uint32_t *portsc =
        (volatile uint32_t *)
        ((uint8_t *)g_xhci.op + 0x400);

    for (uint32_t port = 0;
         port < g_xhci.max_ports;
         port++)
    {
        uint32_t status =
            portsc[port * 4];

        /*
         * PORTSC bit 0:
         * Current Connect Status
         */

        if (status & 1)
        {
            g_xhci.ports[port].connected = 1;

            g_xhci.ports[port].port =
                port + 1;

            kernel_print(
                "[xHCI] USB device detected on port\n"
            );

            kernel_print_hex(
                port + 1
            );

            kernel_print("\n");
        }
    }
}

/*
 * Initialize xHCI
 */

int usb_driver_init(void)
{
    kernel_print(
        "[USB] Searching for xHCI controller...\n"
    );

    uint32_t pci_device =
        pci_find_xhci_controller();

    if (!pci_device)
    {
        kernel_print(
            "[USB] xHCI controller not found\n"
        );

        return USB_ERROR;
    }

    uint64_t bar0 =
        pci_get_bar0(pci_device);

    if (!bar0)
    {
        kernel_print(
            "[USB] Invalid xHCI BAR0\n"
        );

        return USB_ERROR;
    }

    /*
     * Map enough space for capability +
     * operational registers.
     *
     * Runtime/doorbell regions are
     * mapped separately below.
     */

    void *base =
        pci_map_mmio(
            bar0,
            0x10000
        );

    if (!base)
    {
        kernel_print(
            "[USB] xHCI MMIO mapping failed\n"
        );

        return USB_ERROR;
    }

    g_xhci.mmio_base = base;

    g_xhci.cap =
        (xhci_cap_regs_t *)base;

    /*
     * CAPLENGTH specifies where
     * operational registers start.
     */

    uint32_t cap_length =
        g_xhci.cap->cap_length & 0xFF;

    g_xhci.op =
        (xhci_op_regs_t *)
        ((uint8_t *)base +
         cap_length);

    xhci_read_capabilities();

    kernel_print(
        "[xHCI] Controller detected\n"
    );

    kernel_print(
        "[xHCI] Max slots: "
    );

    kernel_print_hex(
        g_xhci.max_slots
    );

    kernel_print("\n");

    kernel_print(
        "[xHCI] Max ports: "
    );

    kernel_print_hex(
        g_xhci.max_ports
    );

    kernel_print("\n");

    /*
     * Reset controller.
     */

    if (xhci_reset() != USB_SUCCESS)
    {
        kernel_print(
            "[xHCI] Reset failed\n"
        );

        return USB_ERROR;
    }

    /*
     * Read page size.
     */

    g_xhci.page_size =
        mmio_read32(
            &g_xhci.op->pagesize
        );

    /*
     * Create command ring.
     */

    if (xhci_create_command_ring()
        != USB_SUCCESS)
    {
        kernel_print(
            "[xHCI] Command ring creation failed\n"
        );

        return USB_ERROR;
    }

    /*
     * Create DCBAA.
     */

    if (xhci_create_dcbaa()
        != USB_SUCCESS)
    {
        kernel_print(
            "[xHCI] DCBAA allocation failed\n"
        );

        return USB_ERROR;
    }

    /*
     * Configure maximum device slots.
     */

    xhci_configure_slots();

    /*
     * Start controller.
     */

    if (xhci_start()
        != USB_SUCCESS)
    {
        kernel_print(
            "[xHCI] Controller start failed\n"
        );

        return USB_ERROR;
    }

    /*
     * Scan initial ports.
     */

    xhci_scan_ports();

    g_xhci.initialized = 1;

    kernel_print(
        "[USB] xHCI initialized successfully\n"
    );

    return USB_SUCCESS;
}

/*
 * Shutdown
 */

void usb_driver_shutdown(void)
{
    if (!g_xhci.initialized)
        return;

    kernel_print(
        "[USB] Shutting down xHCI...\n"
    );

    xhci_stop();

    if (g_xhci.command_ring.trbs)
    {
        dma_free(
            g_xhci.command_ring.trbs,
            sizeof(xhci_trb_t) *
            XHCI_RING_SIZE
        );

        g_xhci.command_ring.trbs = NULL;
    }

    if (g_xhci.dcbaa)
    {
        dma_free(
            g_xhci.dcbaa,
            sizeof(uint64_t) *
            (g_xhci.max_slots + 1)
        );

        g_xhci.dcbaa = NULL;
    }

    g_xhci.initialized = 0;

    kernel_print(
        "[USB] xHCI shutdown complete\n"
    );
}

