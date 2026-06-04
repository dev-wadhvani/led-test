#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "led_strip.h"

#define LED_GPIO     4          // Safe pin on ESP32 DevKit
#define NUM_LEDS     2

static const char *TAG = "LED_PATTERNS";

led_strip_handle_t strip;

// ================== INIT ==================
void led_init(void)
{
    // LED strip common configuration
    led_strip_config_t strip_config = {
        .strip_gpio_num       = LED_GPIO,
        .max_leds             = NUM_LEDS,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_RGB,  // Your LED uses RGB order
        .led_model            = LED_MODEL_WS2812,
        .flags.invert_out     = false,
    };

    // RMT backend configuration
    led_strip_rmt_config_t rmt_config = {
        .clk_src           = RMT_CLK_SRC_DEFAULT,
        .resolution_hz     = 10 * 1000 * 1000,   // 10 MHz
        .mem_block_symbols = 64,
        .flags.with_dma    = false,
    };

    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &strip));
    ESP_ERROR_CHECK(led_strip_clear(strip));
    ESP_LOGI(TAG, "LED strip initialized on GPIO %d with %d LEDs", LED_GPIO, NUM_LEDS);
}

// ================== HELPERS ==================
void set_pixel(uint32_t index, uint8_t r, uint8_t g, uint8_t b)
{
    ESP_ERROR_CHECK(led_strip_set_pixel(strip, index, r, g, b));
}

void show(void)
{
    ESP_ERROR_CHECK(led_strip_refresh(strip));
}

void clear(void)
{
    ESP_ERROR_CHECK(led_strip_clear(strip));
}

// ================== INTERESTING PATTERNS ==================
void pattern_alternating_chase(void)
{
    ESP_LOGI(TAG, "=== Alternating Chase (Red/Green/Blue) ===");
    uint8_t colors[3][3] = {{255,0,0}, {0,255,0}, {0,0,255}};
    for (int c = 0; c < 3; c++) {
        for (int i = 0; i < 2; i++) {
            set_pixel(0, colors[c][0], colors[c][1], colors[c][2]);
            set_pixel(1, 0, 0, 0);
            show();
            vTaskDelay(800 / portTICK_PERIOD_MS);

            set_pixel(0, 0, 0, 0);
            set_pixel(1, colors[c][0], colors[c][1], colors[c][2]);
            show();
            vTaskDelay(800 / portTICK_PERIOD_MS);
        }
    }
}

void pattern_rainbow_cycle(void)
{
    ESP_LOGI(TAG, "=== Rainbow Cycle ===");
    for (int hue = 0; hue < 360; hue += 8) {
        for (int i = 0; i < NUM_LEDS; i++) {
            uint16_t h = (hue + i * 120) % 360;
            uint8_t r = (h < 120) ? 255 - (h % 120)*2 : 0;
            uint8_t g = (h >= 120 && h < 240) ? 255 - ((h-120)%120)*2 : 0;
            uint8_t b = (h >= 240) ? 255 - ((h-240)%120)*2 : 0;
            set_pixel(i, r, g, b);
        }
        show();
        vTaskDelay(40 / portTICK_PERIOD_MS);
    }
}

void pattern_breathing(void)
{
    ESP_LOGI(TAG, "=== Breathing Effect ===");
    for (int br = 0; br <= 255; br += 12) {
        set_pixel(0, br, 0, br/2);
        set_pixel(1, 0, br/2, br);
        show();
        vTaskDelay(25 / portTICK_PERIOD_MS);
    }
    for (int br = 255; br >= 0; br -= 12) {
        set_pixel(0, br, 0, br/2);
        set_pixel(1, 0, br/2, br);
        show();
        vTaskDelay(25 / portTICK_PERIOD_MS);
    }
}

void pattern_theater_chase(void)
{
    ESP_LOGI(TAG, "=== Theater Chase ===");
    for (int i = 0; i < 20; i++) {
        clear();
        set_pixel(i % 2, 255, 80, 0);   // Orange chase
        show();
        vTaskDelay(150 / portTICK_PERIOD_MS);
    }
}

void pattern_color_wipe(void)
{
    ESP_LOGI(TAG, "=== Color Wipe ===");
    uint8_t colors[3][3] = {{255,0,0}, {0,255,0}, {0,0,255}};
    for (int c = 0; c < 3; c++) {
        for (int i = 0; i < NUM_LEDS; i++) {
            set_pixel(i, colors[c][0], colors[c][1], colors[c][2]);
            show();
            vTaskDelay(400 / portTICK_PERIOD_MS);
        }
        vTaskDelay(800 / portTICK_PERIOD_MS);
        clear();
    }
}

// ================== MAIN ==================
void app_main(void)
{
    led_init();

    while (1) {
        pattern_alternating_chase();
        pattern_rainbow_cycle();
        pattern_breathing();
        pattern_theater_chase();
        pattern_color_wipe();

        ESP_LOGI(TAG, "=== Full cycle finished - repeating ===\n");
        vTaskDelay(800 / portTICK_PERIOD_MS);
    }
}