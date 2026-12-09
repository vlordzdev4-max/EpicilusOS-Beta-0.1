#ifndef GRAPHICS_API_H
#define GRAPHICS_API_H

#include <stdint.h>

void gfx_init(void);
void gfx_clear(uint32_t renk);

void gfx_putpixel(uint32_t x, uint32_t y, uint32_t renk);

void gfx_draw_line(int x1,int y1,int x2,int y2,uint32_t renk);

void gfx_draw_rect(int x,int y,int w,int h,uint32_t renk);

void gfx_fill_rect(int x,int y,int w,int h,uint32_t renk);

void gfx_draw_circle(int x,int y,int r,uint32_t renk);

void gfx_fill_circle(int x,int y,int r,uint32_t renk);

void gfx_draw_char(int x,int y,char c,uint32_t renk);

void gfx_draw_string(int x,int y,const char* str,uint32_t renk);

void gfx_draw_image(int x,int y,const void* image);

#endif

