#ifndef D601_GPIO_H
#define D601_GPIO_H

#include <stdint.h>

typedef struct {
    const char *pin;
    const char *alias;
    const char *mode;
    const char *desc;
    uint8_t writable;
} d601_gpio_info_t;

void d601_gpio_init(void);
uint8_t d601_gpio_count(void);
int d601_gpio_get_info(uint8_t index, d601_gpio_info_t *info);
int d601_gpio_find(const char *name, uint8_t *index);
int d601_gpio_read(uint8_t index, uint8_t *value);
int d601_gpio_write(uint8_t index, uint8_t value);
int d601_gpio_toggle(uint8_t index, uint8_t *value);

#endif
