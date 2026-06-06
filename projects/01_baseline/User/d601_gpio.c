#include "d601_gpio.h"
#include "d601_jsonrpc_core.h"
#include "stm32f1xx_hal.h"

#include <string.h>

typedef struct {
    const char *pin;
    const char *alias;
    const char *mode;
    const char *desc;
    GPIO_TypeDef *port;
    uint16_t pin_mask;
    uint8_t writable;
} d601_gpio_entry_t;

static const d601_gpio_entry_t s_gpio_table[] = {
    {"PB5", "led0",   "out", "LED0_RED",  GPIOB, GPIO_PIN_5, 1U},
    {"PE5", "led1",   "out", "LED1_GREEN", GPIOE, GPIO_PIN_5, 1U},
    {"PB0", "lcd_bl", "out", "LCD_BACKLIGHT", GPIOB, GPIO_PIN_0, 1U},
    {"PB1", "gpio1",  "out", "SPARE_GPIO", GPIOB, GPIO_PIN_1, 1U},
};

void d601_gpio_init(void)
{
    GPIO_InitTypeDef gpio;

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    memset(&gpio, 0, sizeof(gpio));
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;

    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_5;
    HAL_GPIO_Init(GPIOB, &gpio);

    gpio.Pin = GPIO_PIN_5;
    HAL_GPIO_Init(GPIOE, &gpio);

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
}

uint8_t d601_gpio_count(void)
{
    return (uint8_t)(sizeof(s_gpio_table) / sizeof(s_gpio_table[0]));
}

int d601_gpio_get_info(uint8_t index, d601_gpio_info_t *info)
{
    const d601_gpio_entry_t *entry;

    if (info == 0 || index >= d601_gpio_count()) {
        return -1;
    }

    entry = &s_gpio_table[index];
    info->pin = entry->pin;
    info->alias = entry->alias;
    info->mode = entry->mode;
    info->desc = entry->desc;
    info->writable = entry->writable;
    return 0;
}

int d601_gpio_find(const char *name, uint8_t *index)
{
    uint8_t i;

    if (name == 0 || index == 0) {
        return -1;
    }

    for (i = 0U; i < d601_gpio_count(); ++i) {
        if (d601_jsonrpc_str_equal_ci(name, s_gpio_table[i].pin) ||
            d601_jsonrpc_str_equal_ci(name, s_gpio_table[i].alias)) {
            *index = i;
            return 0;
        }
    }
    return -1;
}

int d601_gpio_read(uint8_t index, uint8_t *value)
{
    GPIO_PinState state;

    if (value == 0 || index >= d601_gpio_count()) {
        return -1;
    }

    state = HAL_GPIO_ReadPin(s_gpio_table[index].port, s_gpio_table[index].pin_mask);
    *value = (state == GPIO_PIN_SET) ? 1U : 0U;
    return 0;
}

int d601_gpio_write(uint8_t index, uint8_t value)
{
    if (index >= d601_gpio_count() || s_gpio_table[index].writable == 0U) {
        return -1;
    }

    HAL_GPIO_WritePin(s_gpio_table[index].port,
                      s_gpio_table[index].pin_mask,
                      value ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return 0;
}

int d601_gpio_toggle(uint8_t index, uint8_t *value)
{
    if (index >= d601_gpio_count() || s_gpio_table[index].writable == 0U) {
        return -1;
    }

    HAL_GPIO_TogglePin(s_gpio_table[index].port, s_gpio_table[index].pin_mask);
    return d601_gpio_read(index, value);
}
