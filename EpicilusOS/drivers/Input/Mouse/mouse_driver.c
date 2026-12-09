#include "mouse_driver.h"
#include "usb_driver.h"

#include <stdint.h>
#include <stddef.h>

/*
 * EpicilusOS HID Mouse Driver
 *
 * USB/xHCI katmanından gelen HID mouse
 * interrupt-IN reportlarını işler.
 *
 * Beklenen Boot Mouse report:
 *
 * Byte 0:
 *   Bit 0 = Left button
 *   Bit 1 = Right button
 *   Bit 2 = Middle button
 *   Bit 3 = Button 4
 *   Bit 4 = Button 5
 *
 * Byte 1:
 *   X movement (signed)
 *
 * Byte 2:
 *   Y movement (signed)
 *
 * Byte 3:
 *   Wheel (signed, optional)
 */

/* -------------------------------------------------
 * Return codes
 * ------------------------------------------------- */

#define MOUSE_SUCCESS          0
#define MOUSE_ERROR            -1
#define MOUSE_NOT_INITIALIZED  -2
#define MOUSE_INVALID_REPORT   -3
#define MOUSE_NOT_CONNECTED    -4

/* -------------------------------------------------
 * Buttons
 * ------------------------------------------------- */

#define MOUSE_BUTTON_LEFT      (1u << 0)
#define MOUSE_BUTTON_RIGHT     (1u << 1)
#define MOUSE_BUTTON_MIDDLE    (1u << 2)
#define MOUSE_BUTTON_4         (1u << 3)
#define MOUSE_BUTTON_5         (1u << 4)

/* -------------------------------------------------
 * HID report sizes
 * ------------------------------------------------- */

#define MOUSE_BOOT_REPORT_MIN_SIZE 3
#define MOUSE_BOOT_REPORT_WHEEL_SIZE 4

/* -------------------------------------------------
 * Mouse state
 * ------------------------------------------------- */

typedef struct
{
    int32_t x;
    int32_t y;

    uint8_t buttons;

    int8_t wheel;

    uint8_t connected;
    uint8_t initialized;

} mouse_state_t;

static mouse_state_t g_mouse;

/* -------------------------------------------------
 * Kernel / InputManager API
 *
 * These functions must be implemented by
 * EpicilusOS InputManager.
 * ------------------------------------------------- */

extern void kernel_print(
    const char *message
);

extern void input_mouse_move(
    int32_t dx,
    int32_t dy
);

extern void input_mouse_button_down(
    uint8_t button
);

extern void input_mouse_button_up(
    uint8_t button
);

extern void input_mouse_wheel(
    int8_t delta
);

/* -------------------------------------------------
 * Reset mouse state
 * ------------------------------------------------- */

static void mouse_reset_state(void)
{
    g_mouse.x = 0;
    g_mouse.y = 0;

    g_mouse.buttons = 0;

    g_mouse.wheel = 0;

    g_mouse.connected = 0;
}

/* -------------------------------------------------
 * Convert button bit
 * ------------------------------------------------- */

static uint8_t mouse_get_button_mask(
    uint8_t index
)
{
    switch (index)
    {
        case 0:
            return MOUSE_BUTTON_LEFT;

        case 1:
            return MOUSE_BUTTON_RIGHT;

        case 2:
            return MOUSE_BUTTON_MIDDLE;

        case 3:
            return MOUSE_BUTTON_4;

        case 4:
            return MOUSE_BUTTON_5;

        default:
            return 0;
    }
}

/* -------------------------------------------------
 * Process button state changes
 * ------------------------------------------------- */

static void mouse_process_buttons(
    uint8_t new_buttons
)
{
    uint8_t old_buttons =
        g_mouse.buttons;

    for (uint8_t i = 0; i < 5; i++)
    {
        uint8_t mask =
            mouse_get_button_mask(i);

        if (!mask)
            continue;

        uint8_t old_state =
            old_buttons & mask;

        uint8_t new_state =
            new_buttons & mask;

        /*
         * Button pressed
         */

        if (!old_state && new_state)
        {
            input_mouse_button_down(mask);
        }

        /*
         * Button released
         */

        if (old_state && !new_state)
        {
            input_mouse_button_up(mask);
        }
    }

    g_mouse.buttons =
        new_buttons;
}

/* -------------------------------------------------
 * Process HID mouse report
 * ------------------------------------------------- */

int mouse_process_report(
    const uint8_t *report,
    uint32_t length
)
{
    if (!g_mouse.initialized)
        return MOUSE_NOT_INITIALIZED;

    if (!g_mouse.connected)
        return MOUSE_NOT_CONNECTED;

    if (report == NULL)
        return MOUSE_INVALID_REPORT;

    if (length < MOUSE_BOOT_REPORT_MIN_SIZE)
        return MOUSE_INVALID_REPORT;

    /*
     * HID Boot Mouse format:
     *
     * report[0] = buttons
     * report[1] = X
     * report[2] = Y
     */

    uint8_t buttons =
        report[0];

    int8_t dx =
        (int8_t)report[1];

    int8_t dy =
        (int8_t)report[2];

    /*
     * Update absolute accumulated position.
     *
     * Cursor manager can instead maintain
     * the final screen position.
     */

    g_mouse.x += dx;
    g_mouse.y += dy;

    /*
     * Send movement event.
     */

    if (dx != 0 || dy != 0)
    {
        input_mouse_move(
            (int32_t)dx,
            (int32_t)dy
        );
    }

    /*
     * Process buttons.
     */

    mouse_process_buttons(
        buttons
    );

    /*
     * Optional wheel.
     */

    if (length >= MOUSE_BOOT_REPORT_WHEEL_SIZE)
    {
        int8_t wheel =
            (int8_t)report[3];

        g_mouse.wheel =
            wheel;

        if (wheel != 0)
        {
            input_mouse_wheel(
                wheel
            );
        }
    }

    return MOUSE_SUCCESS;
}

/* -------------------------------------------------
 * Mouse connected
 *
 * USB/HID enumeration calls this when
 * a compatible HID mouse is detected.
 * ------------------------------------------------- */

int mouse_device_connect(void)
{
    if (!g_mouse.initialized)
        return MOUSE_NOT_INITIALIZED;

    mouse_reset_state();

    g_mouse.initialized = 1;
    g_mouse.connected = 1;

    kernel_print(
        "[Mouse] HID mouse connected\n"
    );

    return MOUSE_SUCCESS;
}

/* -------------------------------------------------
 * Mouse disconnected
 * ------------------------------------------------- */

void mouse_device_disconnect(void)
{
    if (!g_mouse.connected)
        return;

    /*
     * Release buttons that are still held.
     */

    for (uint8_t i = 0; i < 5; i++)
    {
        uint8_t mask =
            mouse_get_button_mask(i);

        if (g_mouse.buttons & mask)
        {
            input_mouse_button_up(mask);
        }
    }

    g_mouse.buttons = 0;
    g_mouse.connected = 0;

    kernel_print(
        "[Mouse] HID mouse disconnected\n"
    );
}

/* -------------------------------------------------
 * Initialize
 * ------------------------------------------------- */

int mouse_driver_init(void)
{
    mouse_reset_state();

    g_mouse.initialized = 1;

    kernel_print(
        "[Mouse] Initializing HID mouse driver...\n"
    );

    kernel_print(
        "[Mouse] HID mouse driver initialized\n"
    );

    return MOUSE_SUCCESS;
}

/* -------------------------------------------------
 * Shutdown
 * ------------------------------------------------- */

void mouse_driver_shutdown(void)
{
    mouse_device_disconnect();

    g_mouse.initialized = 0;

    kernel_print(
        "[Mouse] HID mouse driver shutdown\n"
    );
}

/* -------------------------------------------------
 * Get accumulated X
 * ------------------------------------------------- */

int32_t mouse_get_x(void)
{
    return g_mouse.x;
}

/* -------------------------------------------------
 * Get accumulated Y
 * ------------------------------------------------- */

int32_t mouse_get_y(void)
{
    return g_mouse.y;
}

/* -------------------------------------------------
 * Get buttons
 * ------------------------------------------------- */

uint8_t mouse_get_buttons(void)
{
    return g_mouse.buttons;
}

/* -------------------------------------------------
 * Get wheel
 * ------------------------------------------------- */

int8_t mouse_get_wheel(void)
{
    return g_mouse.wheel;
}

/* -------------------------------------------------
 * Check connection
 * ------------------------------------------------- */

int mouse_is_connected(void)
{
    return g_mouse.connected != 0;
}

