#ifndef VERTEX_NTS_WINDOW_MANAGER_H
#define VERTEX_NTS_WINDOW_MANAGER_H

#include <stdint.h>

#define WM_SUCCESS      0
#define WM_ERROR       -1
#define WM_INVALID_ID  -2
#define WM_NO_SPACE    -3

#define WM_MAX_WINDOWS 48


int window_manager_init(void);

int window_manager_create(
    int32_t x,
    int32_t y,
    uint32_t width,
    uint32_t height,
    uint32_t *window_id
);

int window_manager_destroy(uint32_t window_id);

int window_manager_move(
    uint32_t window_id,
    int32_t x,
    int32_t y
);

int window_manager_resize(
    uint32_t window_id,
    uint32_t width,
    uint32_t height
);

int window_manager_show(uint32_t window_id);

int window_manager_hide(uint32_t window_id);

int window_manager_focus(uint32_t window_id);

uint32_t window_manager_count(void);

#endif

