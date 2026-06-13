// screen_config.h
#ifndef SCREEN_CONFIG_H
#define SCREEN_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 320

/* Change these if your ST7789 glass has a hidden RAM offset. */
#define X_OFFSET 0
#define Y_OFFSET 0

#define PIN_DIN 0
#define PIN_CLK 1
#define PIN_CS 2
#define PIN_DC 3
#define PIN_RESET 4
#define PIN_BL 5


#ifdef __cplusplus
}
#endif

#endif
