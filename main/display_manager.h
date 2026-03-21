#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include "lvgl.h"
#include <stdbool.h>

// SPI pins
#define LCD_MOSI    23
#define LCD_MISO    19
#define LCD_CLK     18
#define LCD_CS       5
#define LCD_DC       15
#define LCD_RST      4
#define LCD_BL      21

// Touch pins
#define TOUCH_CS    14
#define TOUCH_IRQ   27

// Display resolution
#define LCD_WIDTH   320
#define LCD_HEIGHT  240

void display_init(void);
void display_set_backlight(bool on);
lv_disp_t* display_get_handle(void);

#endif