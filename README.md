
## Intergrate LVGL 

### Step1: download soure code 
    git clone LVGL 

### Step2: copy lv_conf_template.h in lvgl to lv_conf.h 

```
- change #if 0 to #if 1
- add #define LV_CONF_INCLUDE_SIMPLE 1

```

### Step3: add Cmake
```
  add_subdirectory(lib/lvgl)

  target_include_directories(project_name PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/driver
)

target_link_libraries(project_name PRIVATE pico_stdlib hardware_pio hardware_interp
            lvgl
)
```

### Step4: connect LCD and LVGL

1. Create flush call back
```c
#define LCD_HOR_RES SCREEN_WIDTH
#define LCD_VER_RES SCREEN_HEIGHT

static uint16_t buf1[LCD_HOR_RES * 20];

void screen_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1); // start window 
void screen_push_pixels(const uint16_t *pixels, uint32_t len); // draw pixel arr

static void lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;

    screen_set_window(area->x1, area->y1, area->x2, area->y2);
    screen_push_pixels((const uint16_t *)px_map, w * h);

    lv_display_flush_ready(disp);
}


```
 
 2. init LVGL

```c
    lv_init();

    lv_display_t *disp = lv_display_create(LCD_HOR_RES, LCD_VER_RES);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(disp, lvgl_flush_cb);
    lv_display_set_buffers(disp, buf1, NULL, sizeof(buf1), LV_DISPLAY_RENDER_MODE_PARTIAL);
```