#include "display_manager.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_ili9341.h"
#include "esp_lcd_touch_xpt2046.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "DISPLAY";

static esp_lcd_panel_handle_t panel_handle = NULL;
static esp_lcd_touch_handle_t touch_handle = NULL;
static lv_disp_t *disp = NULL;

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[LCD_WIDTH * 20];
static lv_color_t buf2[LCD_WIDTH * 20];


// ---------------- LVGL Flush ----------------
static void lvgl_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map) {
    esp_lcd_panel_handle_t panel = (esp_lcd_panel_handle_t)drv->user_data;

    esp_lcd_panel_draw_bitmap(panel,
                              area->x1, area->y1,
                              area->x2 + 1, area->y2 + 1,
                              color_map);

    lv_disp_flush_ready(drv);
}


// ---------------- Touch ----------------
static void lvgl_touch_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
    esp_lcd_touch_point_data_t touch_data[1];
    uint8_t touch_cnt = 0;

    esp_lcd_touch_read_data(touch_handle);
    esp_lcd_touch_get_coordinates(touch_handle, &touch_data[0].x, &touch_data[0].y,
                                  NULL, &touch_cnt, 1);

    if (touch_cnt > 0) {
        data->point.x = touch_data[0].x;
        data->point.y = touch_data[0].y;
        data->state = LV_INDEV_STATE_PR;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }
}


// ---------------- LVGL Tick ----------------
static void lv_tick_task(void *arg) {
    lv_tick_inc(1);
}


// ---------------- Init ----------------
void display_init(void) {
    ESP_LOGI(TAG, "Initializing SPI bus...");

    spi_bus_config_t buscfg = {
        .mosi_io_num = LCD_MOSI,
        .miso_io_num = LCD_MISO,   // IMPORTANT FIX
        .sclk_io_num = LCD_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_WIDTH * LCD_HEIGHT * 2,
    };
    spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);

    // -------- LCD --------
    esp_lcd_panel_io_handle_t io_handle = NULL;

    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = LCD_DC,
        .cs_gpio_num = LCD_CS,
        .pclk_hz = 40 * 1000 * 1000,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };

    esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &io_handle);

    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    esp_lcd_new_panel_ili9341(io_handle, &panel_config, &panel_handle);

    esp_lcd_panel_reset(panel_handle);
    esp_lcd_panel_init(panel_handle);
    esp_lcd_panel_invert_color(panel_handle, true);

    // esp_lcd_panel_mirror(panel_handle, true, true);
    // esp_lcd_panel_swap_xy(panel_handle, true);
    esp_lcd_panel_swap_xy(panel_handle, true);        // rotate 90° (landscape)
    esp_lcd_panel_mirror(panel_handle, true, true); // only mirror Y axis

    esp_lcd_panel_disp_on_off(panel_handle, true);

    gpio_set_direction(LCD_BL, GPIO_MODE_OUTPUT);
    gpio_set_level(LCD_BL, 1);

    ESP_LOGI(TAG, "LCD initialized!");

    // -------- Touch --------
    esp_lcd_panel_io_handle_t touch_io = NULL;

    esp_lcd_panel_io_spi_config_t touch_io_config = {
        .dc_gpio_num = -1,
        .cs_gpio_num = TOUCH_CS,
        .pclk_hz = 2 * 1000 * 1000,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 3,
    };

    esp_lcd_new_panel_io_spi(SPI2_HOST, &touch_io_config, &touch_io);

    esp_lcd_touch_config_t tp_config = {
        .x_max = LCD_WIDTH,
        .y_max = LCD_HEIGHT,
        .rst_gpio_num = -1,
        .int_gpio_num = TOUCH_IRQ,
        .flags = {
            .swap_xy = 0,
            .mirror_x = 0,
            .mirror_y = 0,
        },
    };

    esp_lcd_touch_new_spi_xpt2046(touch_io, &tp_config, &touch_handle);

    ESP_LOGI(TAG, "Touch initialized!");

    // -------- LVGL --------
    lv_init();

    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, LCD_WIDTH * 20);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = LCD_WIDTH;
    disp_drv.ver_res = LCD_HEIGHT;
    disp_drv.flush_cb = lvgl_flush_cb;
    disp_drv.draw_buf = &draw_buf;
    disp_drv.user_data = panel_handle;

    disp = lv_disp_drv_register(&disp_drv);

    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = lvgl_touch_cb;
    lv_indev_drv_register(&indev_drv);

    // -------- LVGL Tick Timer --------
    const esp_timer_create_args_t periodic_timer_args = {
        .callback = &lv_tick_task,
        .name = "lv_tick"
    };

    esp_timer_handle_t periodic_timer;
    esp_timer_create(&periodic_timer_args, &periodic_timer);
    esp_timer_start_periodic(periodic_timer, 1000);

    ESP_LOGI(TAG, "LVGL initialized!");
}


void display_set_backlight(bool on) {
    gpio_set_level(LCD_BL, on ? 1 : 0);
}

lv_disp_t* display_get_handle(void) {
    return disp;
}