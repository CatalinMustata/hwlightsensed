#include <stdio.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "protocol.h"
#include "tcs34725.h"

static const char *TAG = "LSPD";
#define FW_VERSION "0.1.0"

void app_main(void)
{
#if CONFIG_LS_LED_GPIO >= 0
    // First thing: drive the sensor's LED pin low so the white LED stays off.
    gpio_config_t led = {
        .pin_bit_mask = 1ULL << CONFIG_LS_LED_GPIO,
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&led));
    ESP_ERROR_CHECK(gpio_set_level(CONFIG_LS_LED_GPIO, CONFIG_LS_LED_OFF_LEVEL));
#endif
    i2c_master_bus_config_t bc = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .sda_io_num = CONFIG_LS_I2C_SDA_GPIO,
        .scl_io_num = CONFIG_LS_I2C_SCL_GPIO,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,  // breakouts normally have their own pull-ups
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &bus));

    tcs_cfg_t cfg = {.atime = 0xEB, .gain = 2};  // 50 ms, 16x: mid-ladder start
    tcs34725_handle_t tcs = NULL;
    while (tcs34725_init(bus, cfg, &tcs) != ESP_OK) {
        proto_error("sensor_not_found");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    proto_hello(FW_VERSION);
    ESP_LOGI(TAG, "streaming every >=%d ms", CONFIG_LS_SAMPLE_PERIOD_MS);

    TickType_t last = xTaskGetTickCount();
    for (;;) {
        tcs_raw_t raw;
        cfg = tcs34725_get_cfg(tcs);
        esp_err_t e = tcs34725_read(tcs, &raw, 2000);
        if (e != ESP_OK) {
            proto_error("read_failed");
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }
        proto_sample((uint32_t)(esp_timer_get_time() / 1000), tcs_lux(&raw, &cfg),
                     tcs_cct(&raw), &raw, cfg);

        bool changed;
        tcs_cfg_t next = tcs_autorange(&raw, cfg, &changed);
        if (changed) tcs34725_set_cfg(tcs, next);

        vTaskDelayUntil(&last, pdMS_TO_TICKS(CONFIG_LS_SAMPLE_PERIOD_MS));
    }
}
