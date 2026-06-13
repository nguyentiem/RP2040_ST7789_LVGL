#include"st7789_lcd.h"
#include "lvgl.h"

#define LCD_HOR_RES 240
#define LCD_VER_RES 320

static uint16_t buf1[LCD_HOR_RES * 20];

static void lvgl_flush_cb(lv_display_t *disp,
                          const lv_area_t *area,
                          uint8_t *px_map)
{
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;

    screen_set_window(area->x1, area->y1, area->x2, area->y2);
    screen_push_pixels((uint16_t *)px_map, w * h);

    lv_display_flush_ready(disp);
}

int main() {
   
    screen_config();

     lv_init(); // Khởi tạo thư viện LVGL

       lv_display_t *disp = lv_display_create(LCD_HOR_RES, LCD_VER_RES);

    lv_display_set_flush_cb(disp, lvgl_flush_cb);

    lv_display_set_buffers(
        disp,
        buf1,
        NULL,
        sizeof(buf1),
        LV_DISPLAY_RENDER_MODE_PARTIAL
    );

    lv_obj_t *label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "Hello LVGL + ST7789");
    lv_obj_center(label);

    while (1) {
            lv_tick_inc(5);
        lv_timer_handler();
        sleep_ms(5);
       
    }
}
