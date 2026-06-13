/**
 * Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include"st7789_lcd.h"

#define UNIT_LSB 16            // Số bit dịch cho point cố định 16.16
// Tested with the parts that have the height of 240 and 320

#define IMAGE_SIZE 256         // Kích thước ảnh mẫu 256x256
#define LOG_IMAGE_SIZE 8       // log2(IMAGE_SIZE) = 8

#define SERIAL_CLK_DIV 1.f     // Tốc độ xung serial cho PIO

#ifndef M_PI
#define M_PI 3.14159265358979323846 // Giá trị Pi nếu chưa được định nghĩa
#endif

static  uint sm = 0;                          // Chọn state machine 0
static     PIO pio = pio0;                       // Sử dụng PIO 0
// Format: cmd length (including cmd byte), post delay in units of 5 ms, then cmd payload
// Note the delays have been shortened a little
static const uint8_t st7789_init_seq[] = {
        1, 20, 0x01,                        // Soft reset: lệnh 0x01, delay 100ms
        1, 10, 0x11,                        // Exit sleep mode: lệnh 0x11, delay 50ms
        2, 2, 0x3a, 0x55,                   // Set colour mode: 16-bit RGB565
        2, 0, 0x36, 0x00,                   // Set MADCTL: chế độ địa chỉ và xoay
        5, 0, 0x2a, 0x00, 0x00, SCREEN_WIDTH >> 8, SCREEN_WIDTH & 0xff,   // CASET: giới hạn cột
        5, 0, 0x2b, 0x00, 0x00, SCREEN_HEIGHT >> 8, SCREEN_HEIGHT & 0xff, // RASET: giới hạn hàng
        1, 2, 0x21,                         // Inversion on: lệnh 0x21
        1, 2, 0x13,                         // Normal display on: lệnh 0x13
        1, 2, 0x29,                         // Main screen turn on: lệnh 0x29
        0                                   // Kết thúc dãy lệnh
};

 static inline void lcd_set_dc_cs(bool dc, bool cs) {
    sleep_us(1);                          // Đợi 1 micro giây để tín hiệu ổn định
    gpio_put_masked((1u << PIN_DC) | (1u << PIN_CS), !!dc << PIN_DC | !!cs << PIN_CS);
                                          // Ghi giá trị lên hai chân DC và CS cùng lúc
    sleep_us(1);                          // Đợi 1 micro giây sau khi thay đổi
}

static inline void lcd_write_cmd(PIO pio, uint sm, const uint8_t *cmd, size_t count) {
    st7789_lcd_wait_idle(pio, sm);        // Chờ PIO hoàn thành việc gửi trước đó
    lcd_set_dc_cs(0, 0);                  // DC=0 để gửi lệnh, CS=0 để chọn LCD
    st7789_lcd_put(pio, sm, *cmd++);      // Gửi byte lệnh đầu tiên
    if (count >= 2) {                     // Nếu còn payload dữ liệu sau lệnh
        st7789_lcd_wait_idle(pio, sm);    // Chờ PIO sẵn sàng trước khi gửi dữ liệu
        lcd_set_dc_cs(1, 0);              // DC=1 để gửi dữ liệu, CS vẫn chọn LCD
        for (size_t i = 0; i < count - 1; ++i)
            st7789_lcd_put(pio, sm, *cmd++); // Gửi từng byte dữ liệu
    }
    st7789_lcd_wait_idle(pio, sm);        // Chờ PIO sau khi gửi xong
    lcd_set_dc_cs(1, 1);                  // Giải phóng CS, kết thúc giao tiếp
}

static inline void lcd_write_cmd_only(uint8_t cmd) {
    st7789_lcd_wait_idle(pio, sm); // Đợi PIO trống trước khi đổi chân DC
    gpio_put(PIN_DC, 0);                   // DC = 0: Chế độ nhận Lệnh
    st7789_lcd_put(pio, sm, cmd);  // Gửi byte lệnh qua PIO
}

// Hàm bổ trợ gửi Dữ liệu (Data)
static inline void lcd_write_data(uint8_t data) {
    st7789_lcd_wait_idle(pio, sm); // Đợi PIO trống trước khi đổi chân DC
    gpio_put(PIN_DC, 1);                   // DC = 1: Chế độ nhận Dữ liệu
    st7789_lcd_put(pio, sm, data); // Gửi byte dữ liệu qua PIO
}

 static inline void lcd_init(PIO pio, uint sm, const uint8_t *init_seq) {
    const uint8_t *cmd = init_seq;        // Con trỏ đến đầu dãy lệnh khởi tạo
    while (*cmd) {                        // Lặp tới khi gặp giá trị 0 kết thúc
        lcd_write_cmd(pio, sm, cmd + 2, *cmd);
                                          // Gửi lệnh hiện tại với độ dài do *cmd chỉ ra
        sleep_ms(*(cmd + 1) * 5);         // Delay theo giá trị byte thứ hai nhân 5ms
        cmd += *cmd + 2;                  // Chuyển sang lệnh tiếp theo trong dãy
    }
}

 void st7789_start_pixels(PIO pio, uint sm) {
    uint8_t cmd = 0x2c; // RAMWR           // Lệnh 0x2C để bắt đầu ghi dữ liệu pixel
    lcd_write_cmd(pio, sm, &cmd, 1);       // Gửi lệnh RAMWR
    lcd_set_dc_cs(1, 0);                   // Giữ CS=0 và DC=1 để truyền dữ liệu pixel
}

void screen_config() {
     stdio_init_all();                     // Khởi tạo chuẩn I/O cho Pico

    uint offset = pio_add_program(pio, &st7789_lcd_program);
                                          // Nạp chương trình PIO vào bộ nhớ PIO
    st7789_lcd_program_init(pio, sm, offset, PIN_DIN, PIN_CLK, SERIAL_CLK_DIV);
                                          // Khởi tạo state machine với chân data và clock

    gpio_init(PIN_CS);                    // Khởi tạo chân CS
    gpio_init(PIN_DC);                    // Khởi tạo chân DC
    gpio_init(PIN_RESET);                 // Khởi tạo chân RESET
    gpio_init(PIN_BL);                    // Khởi tạo chân đèn nền BL
    gpio_set_dir(PIN_CS, GPIO_OUT);       // Đặt CS là output
    gpio_set_dir(PIN_DC, GPIO_OUT);       // Đặt DC là output
    gpio_set_dir(PIN_RESET, GPIO_OUT);    // Đặt RESET là output
    gpio_set_dir(PIN_BL, GPIO_OUT);       // Đặt BL là output

    gpio_put(PIN_CS, 1);                  // Tắt chọn LCD ban đầu
    gpio_put(PIN_RESET, 1);               // Đặt RESET lên 1 (cho phép LCD hoạt động)
    lcd_init(pio, sm, st7789_init_seq);   // Gửi chuỗi lệnh khởi tạo LCD
    gpio_put(PIN_BL, 1);                  // Bật đèn nền
}


//   st7789_start_pixels(pio, sm);      // Bắt đầu gửi dữ liệu pixel đến LCD
      
//                 st7789_lcd_put(pio, sm, colour >> 8);
//                                           // Gửi byte cao của màu
//                 st7789_lcd_put(pio, sm, colour & 0xff);

void screen_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1){
     lcd_write_cmd_only(0x2A);          // Lệnh CASET (Column Address Set)
    lcd_write_data(x0 >> 8);      // X bắt đầu (Byte cao)
    lcd_write_data(x0 & 0xFF);    // X bắt đầu (Byte thấp)
    lcd_write_data(x1 >> 8);      // X kết thúc (Byte cao)
    lcd_write_data(x1 & 0xFF);    // X kết thúc (Byte thấp)

    // 2. Thiết lập vùng Hàng (Y-axis)
    lcd_write_cmd_only(0x2B);          // Lệnh RASET (Row Address Set)
    lcd_write_data(y0 >> 8);      // Y bắt đầu (Byte cao)
    lcd_write_data(y0 & 0xFF);    // Y bắt đầu (Byte thấp)
    lcd_write_data(y1 >> 8);      // Y kết thúc (Byte cao)
    lcd_write_data(y1 & 0xFF);    // Y kết thúc (Byte thấp)

    // 3. Báo cho ST7789 chuẩn bị nhận dữ liệu điểm ảnh (Pixel)
    lcd_write_cmd_only(0x2C);          // Lệnh RAMWR (Memory Write)

    // Chuyển sẵn chân DC lên HIGH để các hàm vẽ sau đó chỉ việc đổ dữ liệu màu vào FIFO
    st7789_lcd_wait_idle(pio, sm);
    gpio_put(PIN_DC, 1);
}

void screen_push_pixels(const uint16_t *pixels, uint32_t len)
{
    for (uint32_t i = 0; i < len; ++i) {
        uint16_t colour = pixels[i];
        st7789_lcd_put(pio, sm, colour >> 8);
                                          // Gửi byte cao của màu
        st7789_lcd_put(pio, sm, colour & 0xff);
                                          // Gửi byte thấp của màu
    }
}