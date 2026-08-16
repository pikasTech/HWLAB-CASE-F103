#include "d601_arm2d_demo.h"
#include "d601_lcd.h"
#include "stm32f1xx_hal.h"
#include "arm_2d.h"

#include <stdint.h>
#include <string.h>

#define D601_ARM2D_PFB_WIDTH 240U
#define D601_ARM2D_PFB_LINES 32U
#define D601_RGB565(__R, __G, __B) \
    (uint16_t)((((uint16_t)(__R) & 0xF8U) << 8) | (((uint16_t)(__G) & 0xFCU) << 3) | ((uint16_t)(__B) >> 3))

#define D601_C_BG       D601_RGB565(2, 12, 28)
#define D601_C_BANNER   D601_RGB565(6, 76, 118)
#define D601_C_CARD     D601_RGB565(8, 36, 54)
#define D601_C_PANEL    D601_RGB565(18, 34, 40)
#define D601_C_FOOT     D601_RGB565(4, 22, 34)
#define D601_C_AMBER    D601_RGB565(248, 188, 54)
#define D601_C_GREEN    D601_RGB565(44, 184, 118)
#define D601_C_CYAN     D601_RGB565(42, 198, 216)
#define D601_C_ORANGE   D601_RGB565(238, 96, 54)

static uint16_t s_pfb[D601_ARM2D_PFB_LINES][D601_ARM2D_PFB_WIDTH];
static uint8_t s_arm2d_ready;
static uint32_t s_fps_window_ms;
static uint32_t s_fps_frame_count;
static uint32_t s_fps_value;

static void arm2d_wait(void)
{ }

static void arm2d_tile_bind(arm_2d_tile_t *ptTile, uint16_t width, uint16_t height)
{ }

static void arm2d_fill_local(arm_2d_tile_t *ptTile,
                             int16_t x,
                             int16_t y,
                             int16_t width,
                             int16_t height,
                             uint16_t colour)
{ }

static void arm2d_fill_global(arm_2d_tile_t *ptTile,
                              uint16_t stripe_y,
                              uint16_t stripe_h,
                              uint16_t x,
                              uint16_t y,
                              uint16_t width,
                              uint16_t height,
                              uint16_t colour)
{ }

static void arm2d_render_stripe(uint16_t y, uint16_t stripe_h, uint16_t width, uint16_t height)
{ }

static void arm2d_fps_text(char *text, uint32_t fps)
{ }

static void arm2d_draw_fps(uint16_t height)
{ }

void d601_arm2d_demo_show(void)
{
    uint16_t width;
    uint16_t height;
    uint16_t y;

    width = d601_lcd_get_width();
    height = d601_lcd_get_height();
    if (width > D601_ARM2D_PFB_WIDTH) {
        width = D601_ARM2D_PFB_WIDTH;
    }

    for (y = 0; y < height; y = (uint16_t)(y + D601_ARM2D_PFB_LINES)) {
        uint16_t stripe_h = D601_ARM2D_PFB_LINES;
        if ((uint32_t)y + stripe_h > height) {
            stripe_h = (uint16_t)(height - y);
        }
        arm2d_render_stripe(y, stripe_h, width, height);
    }

    d601_lcd_show_string(20, 22, "ARM-2D", D601_LCD_WHITE, D601_C_BANNER, 3);
    d601_lcd_show_string(25, 102, "RGB565 PFB", D601_LCD_YELLOW, D601_C_CARD, 2);
    d601_lcd_show_string(25, 128, "D601 F103", D601_LCD_WHITE, D601_C_CARD, 2);
    d601_lcd_show_string(25, 198, "BASIC DEMO", D601_LCD_WHITE, D601_C_PANEL, 2);
    arm2d_draw_fps(height);
}

void d601_arm2d_demo_task(void)
{
    d601_arm2d_demo_show();
    ++s_fps_frame_count;
}