idf_component_register(
    SRCS
        "esp32-weather-station.c"
        "wifi_manager.c"
        "weather_api.c"
        "display_manager.c"
    INCLUDE_DIRS "."
    REQUIRES
        esp_wifi
        esp_http_client
        esp_lcd
        nvs_flash
        espressif__esp_lcd_ili9341
        espressif__esp_lcd_touch
        atanisoft__esp_lcd_touch_xpt2046
        lvgl__lvgl
)
