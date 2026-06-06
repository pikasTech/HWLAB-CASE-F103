#include "d601_lcd.h"
#include "stm32f1xx_hal.h"
#include "./SYSTEM/delay/delay.h"

#define D601_LCD_FSMC_NEX 4U
#define D601_LCD_FSMC_AX  10U
#define D601_LCD_BASE ((uint32_t)((0x60000000UL + (0x04000000UL * (D601_LCD_FSMC_NEX - 1U))) | (((1UL << D601_LCD_FSMC_AX) * 2UL) - 2UL)))

typedef struct
{
    volatile uint16_t REG;
    volatile uint16_t RAM;
} d601_lcd_bus_t;

#define D601_LCD ((d601_lcd_bus_t *)D601_LCD_BASE)

static uint16_t s_lcd_id = 0;
static uint16_t s_lcd_width = 240;
static uint16_t s_lcd_height = 320;

static void lcd_write_cmd(uint16_t cmd)
{
    D601_LCD->REG = cmd;
}

static void lcd_write_data(uint16_t data)
{
    D601_LCD->RAM = data;
}

static uint16_t lcd_read_data(void)
{
    volatile uint16_t data;
    data = D601_LCD->RAM;
    return data;
}

static void lcd_gpio_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_RCC_FSMC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;

    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5 |
               GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOD, &gpio);

    gpio.Pin = GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 |
               GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOE, &gpio);

    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_12;
    HAL_GPIO_Init(GPIOG, &gpio);

    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Pin = GPIO_PIN_0;
    HAL_GPIO_Init(GPIOB, &gpio);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
}

static void lcd_fsmc_init(void)
{
    const uint32_t bank_index = (D601_LCD_FSMC_NEX - 1U) * 2U;

    FSMC_Bank1->BTCR[bank_index] = 0x00000000UL;
    FSMC_Bank1->BTCR[bank_index + 1U] = (15UL << 8);
    FSMC_Bank1E->BWTR[bank_index] = (1UL << 8);

    /* SRAM/NOR bank, 16-bit bus, write enabled, extended write timing, memory bank enabled. */
    FSMC_Bank1->BTCR[bank_index] = (1UL << 0) | (1UL << 4) | (1UL << 12) | (1UL << 14);
}

static uint16_t lcd_read_id(void)
{
    uint16_t id;

    lcd_write_cmd(0xD3);
    (void)lcd_read_data();
    (void)lcd_read_data();
    id = lcd_read_data();
    id <<= 8;
    id |= lcd_read_data();
    if (id == 0x9341U) return id;

    lcd_write_cmd(0x04);
    (void)lcd_read_data();
    (void)lcd_read_data();
    id = lcd_read_data();
    id <<= 8;
    id |= lcd_read_data();
    if (id == 0x8552U) return 0x7789U;

    return id;
}

static void lcd_ili9341_init(void)
{
    lcd_write_cmd(0xCF); lcd_write_data(0x00); lcd_write_data(0xC1); lcd_write_data(0x30);
    lcd_write_cmd(0xED); lcd_write_data(0x64); lcd_write_data(0x03); lcd_write_data(0x12); lcd_write_data(0x81);
    lcd_write_cmd(0xE8); lcd_write_data(0x85); lcd_write_data(0x00); lcd_write_data(0x78);
    lcd_write_cmd(0xCB); lcd_write_data(0x39); lcd_write_data(0x2C); lcd_write_data(0x00); lcd_write_data(0x34); lcd_write_data(0x02);
    lcd_write_cmd(0xF7); lcd_write_data(0x20);
    lcd_write_cmd(0xEA); lcd_write_data(0x00); lcd_write_data(0x00);
    lcd_write_cmd(0xC0); lcd_write_data(0x23);
    lcd_write_cmd(0xC1); lcd_write_data(0x10);
    lcd_write_cmd(0xC5); lcd_write_data(0x3E); lcd_write_data(0x28);
    lcd_write_cmd(0xC7); lcd_write_data(0x86);
    lcd_write_cmd(0x36); lcd_write_data(0x48);
    lcd_write_cmd(0x3A); lcd_write_data(0x55);
    lcd_write_cmd(0xB1); lcd_write_data(0x00); lcd_write_data(0x18);
    lcd_write_cmd(0xB6); lcd_write_data(0x08); lcd_write_data(0x82); lcd_write_data(0x27);
    lcd_write_cmd(0xF2); lcd_write_data(0x00);
    lcd_write_cmd(0x26); lcd_write_data(0x01);
    lcd_write_cmd(0xE0);
    lcd_write_data(0x0F); lcd_write_data(0x31); lcd_write_data(0x2B); lcd_write_data(0x0C); lcd_write_data(0x0E);
    lcd_write_data(0x08); lcd_write_data(0x4E); lcd_write_data(0xF1); lcd_write_data(0x37); lcd_write_data(0x07);
    lcd_write_data(0x10); lcd_write_data(0x03); lcd_write_data(0x0E); lcd_write_data(0x09); lcd_write_data(0x00);
    lcd_write_cmd(0xE1);
    lcd_write_data(0x00); lcd_write_data(0x0E); lcd_write_data(0x14); lcd_write_data(0x03); lcd_write_data(0x11);
    lcd_write_data(0x07); lcd_write_data(0x31); lcd_write_data(0xC1); lcd_write_data(0x48); lcd_write_data(0x08);
    lcd_write_data(0x0F); lcd_write_data(0x0C); lcd_write_data(0x31); lcd_write_data(0x36); lcd_write_data(0x0F);
    lcd_write_cmd(0x11);
    delay_ms(120);
    lcd_write_cmd(0x29);
}

static void lcd_st7789_init(void)
{
    lcd_write_cmd(0x11);
    delay_ms(120);
    lcd_write_cmd(0x36); lcd_write_data(0x00);
    lcd_write_cmd(0x3A); lcd_write_data(0x55);
    lcd_write_cmd(0xB2); lcd_write_data(0x0C); lcd_write_data(0x0C); lcd_write_data(0x00); lcd_write_data(0x33); lcd_write_data(0x33);
    lcd_write_cmd(0xB7); lcd_write_data(0x35);
    lcd_write_cmd(0xBB); lcd_write_data(0x32);
    lcd_write_cmd(0xC0); lcd_write_data(0x2C);
    lcd_write_cmd(0xC2); lcd_write_data(0x01);
    lcd_write_cmd(0xC3); lcd_write_data(0x15);
    lcd_write_cmd(0xC4); lcd_write_data(0x20);
    lcd_write_cmd(0xC6); lcd_write_data(0x0F);
    lcd_write_cmd(0xD0); lcd_write_data(0xA4); lcd_write_data(0xA1);
    lcd_write_cmd(0x29);
}

static void lcd_set_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    const uint16_t x2 = x + w - 1U;
    const uint16_t y2 = y + h - 1U;

    lcd_write_cmd(0x2A);
    lcd_write_data(x >> 8);
    lcd_write_data(x & 0xFFU);
    lcd_write_data(x2 >> 8);
    lcd_write_data(x2 & 0xFFU);
    lcd_write_cmd(0x2B);
    lcd_write_data(y >> 8);
    lcd_write_data(y & 0xFFU);
    lcd_write_data(y2 >> 8);
    lcd_write_data(y2 & 0xFFU);
    lcd_write_cmd(0x2C);
}

void d601_lcd_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint32_t count;

    if (x >= s_lcd_width || y >= s_lcd_height || w == 0U || h == 0U) return;
    if ((uint32_t)x + w > s_lcd_width) w = s_lcd_width - x;
    if ((uint32_t)y + h > s_lcd_height) h = s_lcd_height - y;

    lcd_set_window(x, y, w, h);
    count = (uint32_t)w * h;
    while (count--)
    {
        lcd_write_data(color);
    }
}

void d601_lcd_draw_bitmap(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *pixels)
{
    uint16_t row;
    uint16_t col;
    uint16_t out_w;
    uint16_t out_h;

    if (x >= s_lcd_width || y >= s_lcd_height || w == 0U || h == 0U || pixels == 0) return;

    out_w = w;
    out_h = h;
    if ((uint32_t)x + out_w > s_lcd_width) out_w = s_lcd_width - x;
    if ((uint32_t)y + out_h > s_lcd_height) out_h = s_lcd_height - y;

    lcd_set_window(x, y, out_w, out_h);
    for (row = 0; row < out_h; ++row)
    {
        const uint16_t *line = pixels + ((uint32_t)row * w);
        for (col = 0; col < out_w; ++col)
        {
            lcd_write_data(line[col]);
        }
    }
}

void d601_lcd_clear(uint16_t color)
{
    d601_lcd_fill_rect(0, 0, s_lcd_width, s_lcd_height, color);
}

static const uint8_t *glyph5x7(char c)
{
    static const uint8_t blank[5] = {0,0,0,0,0};
    static const uint8_t dash[5] = {0x08,0x08,0x08,0x08,0x08};
    static const uint8_t qmark[5] = {0x02,0x01,0x59,0x05,0x02};
    static const uint8_t g0[5] = {0x3E,0x51,0x49,0x45,0x3E};
    static const uint8_t g1[5] = {0x00,0x42,0x7F,0x40,0x00};
    static const uint8_t g2[5] = {0x42,0x61,0x51,0x49,0x46};
    static const uint8_t g3[5] = {0x21,0x41,0x45,0x4B,0x31};
    static const uint8_t g4[5] = {0x18,0x14,0x12,0x7F,0x10};
    static const uint8_t g5[5] = {0x27,0x45,0x45,0x45,0x39};
    static const uint8_t g6[5] = {0x3C,0x4A,0x49,0x49,0x30};
    static const uint8_t g7[5] = {0x01,0x71,0x09,0x05,0x03};
    static const uint8_t g8[5] = {0x36,0x49,0x49,0x49,0x36};
    static const uint8_t g9[5] = {0x06,0x49,0x49,0x29,0x1E};
    static const uint8_t A[5] = {0x7E,0x11,0x11,0x11,0x7E};
    static const uint8_t C[5] = {0x3E,0x41,0x41,0x41,0x22};
    static const uint8_t D[5] = {0x7F,0x41,0x41,0x22,0x1C};
    static const uint8_t E[5] = {0x7F,0x49,0x49,0x49,0x41};
    static const uint8_t F[5] = {0x7F,0x09,0x09,0x09,0x01};
    static const uint8_t I[5] = {0x00,0x41,0x7F,0x41,0x00};
    static const uint8_t K[5] = {0x7F,0x08,0x14,0x22,0x41};
    static const uint8_t L[5] = {0x7F,0x40,0x40,0x40,0x40};
    static const uint8_t O[5] = {0x3E,0x41,0x41,0x41,0x3E};
    static const uint8_t P[5] = {0x7F,0x09,0x09,0x09,0x06};
    static const uint8_t R[5] = {0x7F,0x09,0x19,0x29,0x46};
    static const uint8_t S[5] = {0x46,0x49,0x49,0x49,0x31};
    static const uint8_t T[5] = {0x01,0x01,0x7F,0x01,0x01};
    static const uint8_t V[5] = {0x1F,0x20,0x40,0x20,0x1F};
    static const uint8_t Y[5] = {0x07,0x08,0x70,0x08,0x07};

    if (c == ' ') return blank;
    if (c == '-') return dash;
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    switch (c)
    {
        case '0': return g0; case '1': return g1; case '2': return g2; case '3': return g3; case '4': return g4;
        case '5': return g5; case '6': return g6; case '7': return g7; case '8': return g8; case '9': return g9;
        case 'A': return A; case 'C': return C; case 'D': return D; case 'E': return E; case 'F': return F;
        case 'I': return I; case 'K': return K; case 'L': return L; case 'O': return O; case 'P': return P;
        case 'R': return R; case 'S': return S; case 'T': return T; case 'V': return V; case 'Y': return Y;
        default: return qmark;
    }
}

static void lcd_draw_char(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale)
{
    uint8_t col;
    const uint8_t *g = glyph5x7(c);
    if (scale == 0U) scale = 1U;

    for (col = 0; col < 6U; ++col)
    {
        uint8_t row;
        uint8_t bits = (col < 5U) ? g[col] : 0;
        for (row = 0; row < 8U; ++row)
        {
            d601_lcd_fill_rect((uint16_t)(x + col * scale), (uint16_t)(y + row * scale), scale, scale,
                               (bits & (1U << row)) ? fg : bg);
        }
    }
}

void d601_lcd_show_string(uint16_t x, uint16_t y, const char *text, uint16_t fg, uint16_t bg, uint8_t scale)
{
    while (*text != '\0')
    {
        lcd_draw_char(x, y, *text, fg, bg, scale);
        x = (uint16_t)(x + 6U * scale);
        ++text;
    }
}

void d601_lcd_init(void)
{
    lcd_gpio_init();
    lcd_fsmc_init();
    delay_ms(50);

    s_lcd_id = lcd_read_id();
    if (s_lcd_id == 0x7789U)
    {
        lcd_st7789_init();
    }
    else
    {
        if (s_lcd_id == 0U || s_lcd_id == 0xFFFFU) s_lcd_id = 0x9341U;
        lcd_ili9341_init();
    }

    s_lcd_width = 240;
    s_lcd_height = 320;
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
}

uint16_t d601_lcd_get_id(void)
{
    return s_lcd_id;
}

uint16_t d601_lcd_get_width(void)
{
    return s_lcd_width;
}

uint16_t d601_lcd_get_height(void)
{
    return s_lcd_height;
}
