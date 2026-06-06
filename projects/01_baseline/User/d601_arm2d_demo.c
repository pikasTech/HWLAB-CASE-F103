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
{
    while (!arm_2d_op_wait_async((arm_2d_op_core_t *)0)) {
    }
}

static void arm2d_tile_bind(arm_2d_tile_t *ptTile, uint16_t width, uint16_t height)
{
    memset(ptTile, 0, sizeof(*ptTile));
    ptTile->tInfo.bIsRoot = 1;
    ptTile->tInfo.bHasEnforcedColour = 1;
    ptTile->tInfo.tColourInfo.chScheme = ARM_2D_COLOUR_RGB565;
    ptTile->tRegion.tSize.iWidth = (int16_t)width;
    ptTile->tRegion.tSize.iHeight = (int16_t)height;
    ptTile->phwBuffer = &s_pfb[0][0];
}

static void arm2d_fill_local(arm_2d_tile_t *ptTile,
                             int16_t x,
                             int16_t y,
                             int16_t width,
                             int16_t height,
                             uint16_t colour)
{
    arm_2d_region_t tRegion;

    if (width <= 0 || height <= 0) {
        return;
    }

    tRegion.tLocation.iX = x;
    tRegion.tLocation.iY = y;
    tRegion.tSize.iWidth = width;
    tRegion.tSize.iHeight = height;

    (void)arm_2d_rgb16_fill_colour(ptTile, &tRegion, colour);
    arm2d_wait();
}

static void arm2d_fill_global(arm_2d_tile_t *ptTile,
                              uint16_t stripe_y,
                              uint16_t stripe_h,
                              uint16_t x,
                              uint16_t y,
                              uint16_t width,
                              uint16_t height,
                              uint16_t colour)
{
    int32_t x0 = x;
    int32_t y0 = y;
    int32_t x1 = (int32_t)x + width;
    int32_t y1 = (int32_t)y + height;
    const int32_t tile_w = ptTile->tRegion.tSize.iWidth;
    const int32_t stripe_bottom = (int32_t)stripe_y + stripe_h;

    if (x0 < 0) x0 = 0;
    if (y0 < (int32_t)stripe_y) y0 = stripe_y;
    if (x1 > tile_w) x1 = tile_w;
    if (y1 > stripe_bottom) y1 = stripe_bottom;
    if (x1 <= x0 || y1 <= y0) {
        return;
    }

    arm2d_fill_local(ptTile,
                     (int16_t)x0,
                     (int16_t)(y0 - stripe_y),
                     (int16_t)(x1 - x0),
                     (int16_t)(y1 - y0),
                     colour);
}

static void arm2d_render_stripe(uint16_t y, uint16_t stripe_h, uint16_t width, uint16_t height)
{
    arm_2d_tile_t tTile;
    uint16_t x;

    arm2d_tile_bind(&tTile, width, stripe_h);
    arm2d_fill_local(&tTile, 0, 0, (int16_t)width, (int16_t)stripe_h, D601_C_BG);

    arm2d_fill_global(&tTile, y, stripe_h, 0, 0, width, 64, D601_C_BANNER);
    arm2d_fill_global(&tTile, y, stripe_h, 0, 64, width, 6, D601_C_AMBER);
    arm2d_fill_global(&tTile, y, stripe_h, 14, 88, 212, 74, D601_C_CARD);
    arm2d_fill_global(&tTile, y, stripe_h, 14, 178, 212, 90, D601_C_PANEL);
    arm2d_fill_global(&tTile, y, stripe_h, 0, (uint16_t)(height - 28U), width, 28, D601_C_FOOT);

    arm2d_fill_global(&tTile, y, stripe_h, 24, 224, 66, 12, D601_C_GREEN);
    arm2d_fill_global(&tTile, y, stripe_h, 24, 242, 132, 12, D601_C_CYAN);
    arm2d_fill_global(&tTile, y, stripe_h, 24, 260, 174, 12, D601_C_ORANGE);

    for (x = 0; x < width; x = (uint16_t)(x + 24U)) {
        const uint16_t block_h = (uint16_t)(18U + ((x / 24U) & 3U) * 8U);
        arm2d_fill_global(&tTile, y, stripe_h, x, (uint16_t)(height - 28U - block_h), 16, block_h, D601_C_AMBER);
    }

    for (x = 0; x < width; x = (uint16_t)(x + 12U)) {
        const uint16_t dot_y = (uint16_t)(168U + (x / 4U));
        arm2d_fill_global(&tTile, y, stripe_h, x, dot_y, 8, 8, D601_C_CYAN);
    }

    d601_lcd_draw_bitmap(0, y, width, stripe_h, &s_pfb[0][0]);
}

static void arm2d_fps_text(char *text, uint32_t fps)
{
    if (fps > 999U) {
        fps = 999U;
    }

    text[0] = 'F';
    text[1] = 'P';
    text[2] = 'S';
    text[3] = ' ';
    text[4] = (char)('0' + (fps / 100U));
    text[5] = (char)('0' + ((fps / 10U) % 10U));
    text[6] = (char)('0' + (fps % 10U));
    text[7] = '\0';
}

static void arm2d_draw_fps(uint16_t height)
{
    char text[8];
    uint16_t y;

    y = (height > 24U) ? (uint16_t)(height - 24U) : 0U;
    arm2d_fps_text(text, s_fps_value);
    d601_lcd_fill_rect(8, y, 100, 20, D601_C_FOOT);
    d601_lcd_show_string(12, (uint16_t)(y + 2U), text, D601_C_AMBER, D601_C_FOOT, 2);
}

void d601_arm2d_demo_show(void)
{
    uint16_t width;
    uint16_t height;
    uint16_t y;

    if (!s_arm2d_ready) {
        arm_2d_init();
        s_arm2d_ready = 1;
    }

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
    uint32_t now;
    uint32_t elapsed;

    now = HAL_GetTick();
    if (s_fps_window_ms == 0U) {
        s_fps_window_ms = now;
    } else {
        elapsed = now - s_fps_window_ms;
        if (elapsed >= 1000U) {
            s_fps_value = (s_fps_frame_count * 1000U + (elapsed / 2U)) / elapsed;
            s_fps_frame_count = 0U;
            s_fps_window_ms = now;
        }
    }

    d601_arm2d_demo_show();
    ++s_fps_frame_count;
}
