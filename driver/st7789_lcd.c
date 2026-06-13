/**
 * Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "st7789_lcd.h"

#define SERIAL_CLK_DIV 1.f

#define ST7789_SWRESET 0x01
#define ST7789_SLPOUT  0x11
#define ST7789_NORON   0x13
#define ST7789_INVON   0x21
#define ST7789_CASET   0x2A
#define ST7789_RASET   0x2B
#define ST7789_RAMWR   0x2C
#define ST7789_MADCTL  0x36
#define ST7789_COLMOD  0x3A
#define ST7789_DISPON  0x29

static uint sm = 0;
static PIO pio = pio0;
static bool configured = false;

/* Format: command length including command byte, post delay in 5 ms units, payload. */
static const uint8_t st7789_init_seq[] = {
    1, 30, ST7789_SWRESET,
    1, 30, ST7789_SLPOUT,
    2,  2, ST7789_COLMOD, 0x55,
    2,  0, ST7789_MADCTL, 0x00,
    5,  0, ST7789_CASET,
            (X_OFFSET >> 8) & 0xFF, X_OFFSET & 0xFF,
            ((X_OFFSET + SCREEN_WIDTH - 1) >> 8) & 0xFF,
            (X_OFFSET + SCREEN_WIDTH - 1) & 0xFF,
    5,  0, ST7789_RASET,
            (Y_OFFSET >> 8) & 0xFF, Y_OFFSET & 0xFF,
            ((Y_OFFSET + SCREEN_HEIGHT - 1) >> 8) & 0xFF,
            (Y_OFFSET + SCREEN_HEIGHT - 1) & 0xFF,
    1,  2, ST7789_INVON,
    1,  2, ST7789_NORON,
    1, 20, ST7789_DISPON,
    0
};

static inline void lcd_set_dc_cs(bool dc, bool cs)
{
    sleep_us(1);
    gpio_put_masked((1u << PIN_DC) | (1u << PIN_CS),
                    (!!dc << PIN_DC) | (!!cs << PIN_CS));
    sleep_us(1);
}

static void lcd_write_cmd(PIO pio, uint sm, const uint8_t *cmd, size_t count)
{
    if(count == 0) return;

    st7789_lcd_wait_idle(pio, sm);
    lcd_set_dc_cs(false, false);
    st7789_lcd_put(pio, sm, *cmd++);

    if(count > 1) {
        st7789_lcd_wait_idle(pio, sm);
        lcd_set_dc_cs(true, false);
        for(size_t i = 0; i < count - 1; ++i) {
            st7789_lcd_put(pio, sm, *cmd++);
        }
    }

    st7789_lcd_wait_idle(pio, sm);
    lcd_set_dc_cs(true, true);
}

static void lcd_init(PIO pio, uint sm, const uint8_t *init_seq)
{
    const uint8_t *cmd = init_seq;

    while(*cmd) {
        lcd_write_cmd(pio, sm, cmd + 2, *cmd);
        sleep_ms(*(cmd + 1) * 5);
        cmd += *cmd + 2;
    }
}

static void st7789_start_pixels(PIO pio, uint sm)
{
    const uint8_t cmd = ST7789_RAMWR;

    lcd_write_cmd(pio, sm, &cmd, 1);
    lcd_set_dc_cs(true, false);
}

void screen_config(void)
{
    if(configured) return;
    configured = true;

    stdio_init_all();

    gpio_init(PIN_CS);
    gpio_init(PIN_DC);
    gpio_init(PIN_RESET);
    gpio_init(PIN_BL);
    gpio_set_dir(PIN_CS, GPIO_OUT);
    gpio_set_dir(PIN_DC, GPIO_OUT);
    gpio_set_dir(PIN_RESET, GPIO_OUT);
    gpio_set_dir(PIN_BL, GPIO_OUT);

    gpio_put(PIN_CS, 1);
    gpio_put(PIN_DC, 1);
    gpio_put(PIN_BL, 0);

    gpio_put(PIN_RESET, 1);
    sleep_ms(5);
    gpio_put(PIN_RESET, 0);
    sleep_ms(20);
    gpio_put(PIN_RESET, 1);
    sleep_ms(120);

    uint offset = pio_add_program(pio, &st7789_lcd_program);
    st7789_lcd_program_init(pio, sm, offset, PIN_DIN, PIN_CLK, SERIAL_CLK_DIV);

    lcd_init(pio, sm, st7789_init_seq);
    gpio_put(PIN_BL, 1);
}

void screen_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint16_t xs = x0 + X_OFFSET;
    uint16_t xe = x1 + X_OFFSET;
    uint16_t ys = y0 + Y_OFFSET;
    uint16_t ye = y1 + Y_OFFSET;

    uint8_t caset[] = {
        ST7789_CASET,
        xs >> 8, xs & 0xFF,
        xe >> 8, xe & 0xFF
    };
    uint8_t raset[] = {
        ST7789_RASET,
        ys >> 8, ys & 0xFF,
        ye >> 8, ye & 0xFF
    };

    lcd_write_cmd(pio, sm, caset, sizeof(caset));
    lcd_write_cmd(pio, sm, raset, sizeof(raset));
    st7789_start_pixels(pio, sm);
}

void screen_push_pixels(const uint16_t *pixels, uint32_t len)
{
    for(uint32_t i = 0; i < len; ++i) {
        uint16_t colour = pixels[i];
        st7789_lcd_put(pio, sm, colour >> 8);
        st7789_lcd_put(pio, sm, colour & 0xFF);
    }

    st7789_lcd_wait_idle(pio, sm);
    lcd_set_dc_cs(true, true);
}
