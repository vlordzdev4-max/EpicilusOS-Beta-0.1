#ifndef VERTEX_NTS_CURSOR_H
#define VERTEX_NTS_CURSOR_H

#include <stdint.h>

#define CURSOR_WIDTH 16
#define CURSOR_HEIGHT 16

#define CURSOR_TRANSPARENT 0
#define CURSOR_BLACK       1
#define CURSOR_WHITE       2

/*
 * Cursor hotspot.
 *
 * (0,0) = click point of the cursor
 */
#define CURSOR_HOTSPOT_X 0
#define CURSOR_HOTSPOT_Y 0

extern const uint8_t cursor_bitmap[CURSOR_HEIGHT][CURSOR_WIDTH];

/*
 * Cursor initialization
 */
int cursor_init(void);

/*
 * Cursor shutdown
 */
void cursor_shutdown(void);

/*
 * Set cursor position
 */
void cursor_set_position(int32_t x, int32_t y);

/*
 * Move cursor
 */
void cursor_move(int32_t dx, int32_t dy);

/*
 * Draw cursor
 */
void cursor_draw(void);

/*
 * Cursor visibility
 */
void cursor_show(void);
void cursor_hide(void);

/*
 * Cursor status
 */
int cursor_is_visible(void);

int32_t cursor_get_x(void);
int32_t cursor_get_y(void);

#endif