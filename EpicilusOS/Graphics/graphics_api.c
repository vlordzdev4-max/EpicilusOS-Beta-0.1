#include "graphics_api.h"
#include "drivers/Video/framebuffer.h"

void gfx_init(void)
{
    // Grafik sistemi başlatma işlemleri (gerekirse)
}

void gfx_clear(uint32_t renk)
{
    ekrani_doldur(renk);
}

void gfx_putpixel(uint32_t x, uint32_t y, uint32_t renk)
{
    piksel_ciz(x, y, renk);
}

void gfx_draw_line(int x1, int y1, int x2, int y2, uint32_t renk)
{
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (1)
    {
        gfx_putpixel(x1, y1, renk);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy)
        {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx)
        {
            err += dx;
            y1 += sy;
        }
    }
}

void gfx_draw_rect(int x, int y, int w, int h, uint32_t renk)
{
    gfx_draw_line(x, y, x + w, y, renk);         // Üst
    gfx_draw_line(x, y + h, x + w, y + h, renk); // Alt
    gfx_draw_line(x, y, x, y + h, renk);         // Sol
    gfx_draw_line(x + w, y, x + w, y + h, renk); // Sağ
}

void gfx_fill_rect(int x, int y, int w, int h, uint32_t renk)
{
    for (int yy = y; yy < y + h; yy++)
    {
        for (int xx = x; xx < x + w; xx++)
        {
            gfx_putpixel(xx, yy, renk);
        }
    }
}

void gfx_draw_circle(int x, int y, int r, uint32_t renk)
{
    int dx = r;
    int dy = 0;
    int err = 0;

    while (dx >= dy)
    {
        gfx_putpixel(x + dx, y + dy, renk);
        gfx_putpixel(x + dy, y + dx, renk);
        gfx_putpixel(x - dy, y + dx, renk);
        gfx_putpixel(x - dx, y + dy, renk);
        gfx_putpixel(x - dx, y - dy, renk);
        gfx_putpixel(x - dy, y - dx, renk);
        gfx_putpixel(x + dy, y - dx, renk);
        gfx_putpixel(x + dx, y - dy, renk);

        if (err <= 0)
        {
            dy += 1;
            err += 2 * dy + 1;
        }
        if (err > 0)
        {
            dx -= 1;
            err -= 2 * dx + 1;
        }
    }
}

void gfx_fill_circle(int x, int y, int r, uint32_t renk)
{
    for (int dy = -r; dy <= r; dy++)
    {
        for (int dx = -r; dx <= r; dx++)
        {
            if (dx * dx + dy * dy <= r * r)
            {
                gfx_putpixel(x + dx, y + dy, renk);
            }
        }
    }
}

void gfx_draw_char(int x, int y, char c, uint32_t renk)
{
    // PSF font entegrasyonu buraya eklenecek
}

void gfx_draw_string(int x, int y, const char* str, uint32_t renk)
{
    int cx = x;
    while (*str)
    {
        gfx_draw_char(cx, y, *str, renk);
        cx += 8; // Karakter genişliğine göre artırılır
        str++;
    }
}

void gfx_draw_image(int x, int y, const void* image)
{
    // Resim/buffer kopyalama işlemleri buraya eklenecek
}

