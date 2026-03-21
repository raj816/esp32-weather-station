#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "display_manager.h"
#include "lvgl.h"
#include "esp_log.h"
#include "wifi_manager.h"
static const char *TAG = "MAIN";

static SemaphoreHandle_t lvgl_mutex;


// ---------------- LVGL Task ----------------
static void lvgl_task(void *pvParameters) {
    while (1) {
        xSemaphoreTake(lvgl_mutex, portMAX_DELAY);
        lv_timer_handler();
        xSemaphoreGive(lvgl_mutex);

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}


// ---------------- Main ----------------
void app_main(void) {
    ESP_LOGI(TAG, "Starting display test...");

    lvgl_mutex = xSemaphoreCreateMutex();

    wifi_manager_init();
    if (wifi_manager_is_connected()) {
        ESP_LOGI(TAG, "WiFi Ready!");
    } 
    else {
        ESP_LOGE(TAG, "WiFi Failed!");
    }
    
    display_init();

    xTaskCreate(lvgl_task, "LVGL", 4096, NULL, 5, NULL);

    // -------- Test 1 RED --------
    xSemaphoreTake(lvgl_mutex, portMAX_DELAY);
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_hex(0xFF0000), 0);
    xSemaphoreGive(lvgl_mutex);

    vTaskDelay(pdMS_TO_TICKS(2000));

    // -------- Test 2 GREEN --------
    xSemaphoreTake(lvgl_mutex, portMAX_DELAY);
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_hex(0x00FF00), 0);
    xSemaphoreGive(lvgl_mutex);

    vTaskDelay(pdMS_TO_TICKS(2000));

    // -------- Test 3 BLUE --------
    xSemaphoreTake(lvgl_mutex, portMAX_DELAY);
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_hex(0x0000FF), 0);
    xSemaphoreGive(lvgl_mutex);

    vTaskDelay(pdMS_TO_TICKS(2000));

    // -------- Test 4 TEXT --------
    xSemaphoreTake(lvgl_mutex, portMAX_DELAY);

    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_hex(0x000000), 0);

    lv_obj_t *label = lv_label_create(lv_scr_act());
    lv_label_set_text(label, "Hello Raj!\nDisplay Working!");
    lv_obj_set_style_text_color(label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(label);

    xSemaphoreGive(lvgl_mutex);

    ESP_LOGI(TAG, "Display test complete!");

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}