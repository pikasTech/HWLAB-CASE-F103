#ifndef D601_LCD_H
#define D601_LCD_H

#include <stdint.h>

#define D601_LCD_BLACK   0x0000U
#define D601_LCD_BLUE    0x001FU
#define D601_LCD_RED     0xF800U
#define D601_LCD_GREEN   0x07E0U
#define D601_LCD_CYAN    0x07FFU
#define D601_LCD_YELLOW  0xFFE0U
#define D601_LCD_WHITE   0xFFFFU

void d601_lcd_init(void);
void d601_lcd_clear(uint16_t color);
void d601_lcd_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void d601_lcd_draw_bitmap(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *pixels);
void d601_lcd_show_string(uint16_t x, uint16_t y, const char *text, uint16_t fg, uint16_t bg, uint8_t scale);
uint16_t d601_lcd_get_id(void);
uint16_t d601_lcd_get_width(void);
uint16_t d601_lcd_get_height(void);

#endif
