/**
 * @file lv_conf.h
 * LVGL v8.3 configuration for STM32F103ZE (72MHz, 64KB RAM)
 */

#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/* Color depth: 16-bit RGB565 */
#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 1

/* Memory settings - very tight for 64KB RAM */
#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE (32 * 1024U)

/* Tick: use lv_tick_set() from SysTick */
#define LV_TICK_CUSTOM 0

/* Display buffer: 1/10 screen (240*320*2/10 = 15KB) */
#define LV_HOR_RES_MAX 240
#define LV_VER_RES_MAX 320

/* Use LVGL built-in fonts (only necessary ones) */
#define LV_FONT_MONTSERRAT_8 1
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_DEFAULT &lv_font_montserrat_12

/* Enable basic widgets */
#define LV_USE_BTN 1
#define LV_USE_LABEL 1
#define LV_USE_BAR 1
#define LV_USE_SLIDER 1
#define LV_USE_SWITCH 1
#define LV_USE_ROLLER 1
#define LV_USE_DROPDOWN 1
#define LV_USE_CHART 1
#define LV_USE_ARC 1
#define LV_USE_LINE 1
#define LV_USE_SPINNER 1

/* Enable animations */
#define LV_USE_ANIMATION 1

/* Disable GPU, file system, PNG, BMP, SJPG to save RAM */
#define LV_USE_GPU 0
#define LV_USE_FILESYSTEM 0
#define LV_USE_PNG 0
#define LV_USE_BMP 0
#define LV_USE_SJPG 0
#define LV_USE_QOI 0

/* Logging via printf */
#define LV_USE_LOG 0

/* Assert */
#define LV_ASSERT_HANDLER_INCLUDE <stdlib.h>
#define LV_ASSERT_HANDLER while(1);

/* Use tiny printf */
#define LV_SPRINTF_CUSTOM 0

#endif /* LV_CONF_H */
