    // st7789_lcd.h
#ifndef ST7789_LCD_H
#define ST7789_LCD_H

#ifdef __cplusplus
extern "C" {
#endif
#include <stdio.h>             // Thư viện chuẩn cho input/output (stdio_init_all)
#include <math.h>              // Thư viện toán học để dùng cosf, sinf

#include "pico/stdlib.h"      // Pico SDK: định nghĩa GPIO, timer, stdio, v.v.
#include "hardware/pio.h"     // Pico SDK: API cho programmable IO
#include "hardware/gpio.h"    // Pico SDK: API cho GPIO
#include "hardware/interp.h"  // Pico SDK: API cho bộ nội suy (interp)

#include "st7789_lcd.pio.h"   // Chương trình PIO đã biên dịch cho ST7789

#include "screen_config.h"    // Định nghĩa chân PIN_CS, PIN_DC, PIN_RESET, PIN_BL, v.v.

void screen_config(void);

void screen_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void screen_push_pixels(const uint16_t *pixels, uint32_t len);


#ifdef __cplusplus
}
#endif

#endif
