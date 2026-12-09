#ifndef VERTEX_NTS_MOUSE_DRIVER_H
#define VERTEX_NTS_MOUSE_DRIVER_H

#include <stdint.h>

#define MOUSE_SUCCESS          0
#define MOUSE_ERROR            -1
#define MOUSE_NOT_INITIALIZED  -2
#define MOUSE_INVALID_REPORT   -3
#define MOUSE_NOT_CONNECTED    -4

#define MOUSE_BUTTON_LEFT      (1u << 0)
#define MOUSE_BUTTON_RIGHT     (1u << 1)
#define MOUSE_BUTTON_MIDDLE    (1u << 2)
#define MOUSE_BUTTON_4         (1u << 3)
#define MOUSE_BUTTON_5         (1u << 4)

int mouse_driver_init(void);

int mouse_device_connect(void);

void mouse_device_disconnect(void);

int mouse_process_report(
    const uint8_t *report,
    uint32_t length
);

void mouse_driver_shutdown(void);

int32_t mouse_get_x(void);

int32_t mouse_get_y(void);

uint8_t mouse_get_buttons(void);

int8_t mouse_get_wheel(void);

int mouse_is_connected(void);

#endif

