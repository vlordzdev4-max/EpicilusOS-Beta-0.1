#include "WindowManager.h"
#include <stdint.h>

#define WM_SUCCESS      0
#define WM_ERROR       -1
#define WM_INVALID_ID  -2
#define WM_NO_SPACE    -3

#define WM_MAX_WINDOWS 48

typedef struct
{
    uint32_t id;

    int32_t x;
    int32_t y;

    uint32_t width;
    uint32_t height;

    uint8_t visible;
    uint8_t focused;
    uint8_t active;

    /*
     * Z-order:
     * Büyük değer = daha önde
     */
    uint32_t z_order;

} wm_window_t;


/*
 * Window listesi
 */
static wm_window_t g_windows[WM_MAX_WINDOWS];

static uint32_t g_window_count = 0;
static uint32_t g_next_window_id = 1;


/*
---------------------------------------------------
Internal helpers
---------------------------------------------------
*/

static wm_window_t *wm_find_window(uint32_t id)
{
    for (uint32_t i = 0; i < WM_MAX_WINDOWS; i++)
    {
        if (g_windows[i].active &&
            g_windows[i].id == id)
        {
            return &g_windows[i];
        }
    }

    return NULL;
}


static wm_window_t *wm_find_free_slot(void)
{
    for (uint32_t i = 0; i < WM_MAX_WINDOWS; i++)
    {
        if (!g_windows[i].active)
        {
            return &g_windows[i];
        }
    }

    return NULL;
}


/*
-------------------------------------------------------
Initialization
-------------------------------------------------------
*/

int window_manager_init(void)
{
    for (uint32_t i = 0; i < WM_MAX_WINDOWS; i++)
    {
        g_windows[i].id = 0;

        g_windows[i].x = 0;
        g_windows[i].y = 0;

        g_windows[i].width = 0;
        g_windows[i].height = 0;

        g_windows[i].visible = 0;
        g_windows[i].focused = 0;
        g_windows[i].active = 0;

        g_windows[i].z_order = 0;
    }

    g_window_count = 0;
    g_next_window_id = 1;

    return WM_SUCCESS;
}


/*
-------------------------------------------------------
Create Window
-------------------------------------------------------
*/

int window_manager_create(
    int32_t x,
    int32_t y,
    uint32_t width,
    uint32_t height,
    uint32_t *window_id)
{
    if (window_id == NULL)
        return WM_ERROR;

    if (width == 0 || height == 0)
        return WM_ERROR;

    if (g_window_count >= WM_MAX_WINDOWS)
        return WM_NO_SPACE;

    wm_window_t *window =
        wm_find_free_slot();

    if (window == NULL)
        return WM_NO_SPACE;


    window->id = g_next_window_id++;

    window->x = x;
    window->y = y;

    window->width = width;
    window->height = height;

    window->visible = 1;
    window->focused = 1;
    window->active = 1;

    window->z_order = g_window_count;


    /*
     * Yeni pencere oluşturuldu.
     */

    g_window_count++;

    *window_id = window->id;


    /*
     * Yeni pencereyi focusla.
     */

    window_manager_focus(window->id);

    return WM_SUCCESS;
}


/*
-------------------------------------------------------
Destroy Window
-------------------------------------------------------
*/

int window_manager_destroy(uint32_t window_id)
{
    wm_window_t *window =
        wm_find_window(window_id);

    if (window == NULL)
        return WM_INVALID_ID;


    window->active = 0;
    window->visible = 0;
    window->focused = 0;

    window->id = 0;


    if (g_window_count > 0)
        g_window_count--;


    /*
     * Gerçek renderer bağlandığında
     * pencerenin bulunduğu alan burada
     * yeniden çizilecek.
     */

    return WM_SUCCESS;
}


/*
-------------------------------------------------------
Move Window
-------------------------------------------------------
*/

/*
 * Buradan devam edeceğiz.
 */

int window_manager_move(uint32_t id, int32_t x, int32_t y)
{
    wm_window_t *w = wm_find_window(id);
    if (!w) return WM_INVALID_ID;

    w->x = x;
    w->y = y;

    return WM_SUCCESS;
}

/*
--------------------------------------
Resize Window
-------------------------------------
*/

int window_manager_resize(uint32_t id,
                          uint32_t width,
                          uint32_t height)
{
    wm_window_t *w = wm_find_window(id);
    if (!w) return WM_INVALID_ID;
    if (!width || !height) return WM_ERROR;

    w->width = width;
    w->height = height;

    return WM_SUCCESS;
}

/*
--------------------------------------
Show / Hide
-------------------------------------
*/

int window_manager_show(uint32_t id)
{
    wm_window_t *w = wm_find_window(id);
    if (!w) return WM_INVALID_ID;

    w->visible = 1;
    return WM_SUCCESS;
}

int window_manager_hide(uint32_t id)
{
    wm_window_t *w = wm_find_window(id);
    if (!w) return WM_INVALID_ID;

    w->visible = 0;
    w->focused = 0;

    return WM_SUCCESS;
}

/*
--------------------------------------
Focus
-------------------------------------
*/

int window_manager_focus(uint32_t id)
{
    wm_window_t *w = wm_find_window(id);
    if (!w) return WM_INVALID_ID;

    uint32_t z = 0;

    for (uint32_t i = 0; i < WM_MAX_WINDOWS; i++)
    {
        if (g_windows[i].active)
        {
            g_windows[i].focused = 0;
            if (g_windows[i].z_order > z)
                z = g_windows[i].z_order;
        }
    }

    w->z_order = z + 1;
    w->focused = 1;
    w->visible = 1;

    return WM_SUCCESS;
}

/*
----------------------------------------
Window Count
----------------------------------------
*/

uint32_t window_manager_count(void)
{
    return g_window_count;
}

