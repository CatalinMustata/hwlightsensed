#include "tcs34725.h"
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"

#define ADDR 0x29
#define CMD 0x80
#define CMD_AUTOINC (CMD | 0x20)
#define REG_ENABLE 0x00
#define REG_ATIME 0x01
#define REG_CONTROL 0x0F
#define REG_ID 0x12
#define REG_STATUS 0x13
#define REG_CDATAL 0x14
#define EN_PON 0x01
#define EN_AEN 0x02
#define ST_AVALID 0x01
#define I2C_TO_MS 100

static const char *TAG = "tcs34725";

struct tcs34725 {
    i2c_master_dev_handle_t dev;
    tcs_cfg_t cfg;
    int64_t ready_at_us;  // earliest time a *fresh* integration can be complete
};

static void note_integration_started(struct tcs34725 *t, float cycles)
{
    t->ready_at_us = esp_timer_get_time() + (int64_t)(tcs_integration_ms(t->cfg.atime) * 1000.f * cycles);
}

static esp_err_t wr(struct tcs34725 *t, uint8_t reg, uint8_t v)
{
    uint8_t buf[2] = {CMD | reg, v};
    return i2c_master_transmit(t->dev, buf, 2, I2C_TO_MS);
}

static esp_err_t rd(struct tcs34725 *t, uint8_t reg, uint8_t *dst, size_t n)
{
    uint8_t cmd = CMD_AUTOINC | reg;
    return i2c_master_transmit_receive(t->dev, &cmd, 1, dst, n, I2C_TO_MS);
}

esp_err_t tcs34725_set_cfg(tcs34725_handle_t t, tcs_cfg_t cfg)
{
    esp_err_t e = wr(t, REG_ATIME, cfg.atime);
    if (e == ESP_OK) e = wr(t, REG_CONTROL, cfg.gain & 3);
    if (e == ESP_OK) {
        t->cfg = cfg;
        note_integration_started(t, 2.0f);  // the cycle in flight used the old settings
    }
    return e;
}

tcs_cfg_t tcs34725_get_cfg(tcs34725_handle_t t) { return t->cfg; }

esp_err_t tcs34725_init(i2c_master_bus_handle_t bus, tcs_cfg_t cfg, tcs34725_handle_t *out)
{
    struct tcs34725 *t = calloc(1, sizeof(*t));
    if (!t) return ESP_ERR_NO_MEM;
    i2c_device_config_t dc = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = ADDR,
        .scl_speed_hz = 400000,
    };
    esp_err_t e = i2c_master_bus_add_device(bus, &dc, &t->dev);
    if (e != ESP_OK) goto fail;

    uint8_t id = 0;
    e = rd(t, REG_ID, &id, 1);
    if (e != ESP_OK) { ESP_LOGE(TAG, "no response at 0x29 (%s)", esp_err_to_name(e)); goto fail; }
    if (id != 0x44 && id != 0x4D) { ESP_LOGE(TAG, "unexpected ID 0x%02x", id); e = ESP_ERR_NOT_FOUND; goto fail; }
    ESP_LOGI(TAG, "found chip ID 0x%02x", id);

    if ((e = wr(t, REG_ENABLE, EN_PON)) != ESP_OK) goto fail;
    vTaskDelay(pdMS_TO_TICKS(3));  // oscillator warm-up after PON
    if ((e = wr(t, REG_ENABLE, EN_PON | EN_AEN)) != ESP_OK) goto fail;
    if ((e = tcs34725_set_cfg(t, cfg)) != ESP_OK) goto fail;
    *out = t;
    return ESP_OK;
fail:
    if (t->dev) i2c_master_bus_rm_device(t->dev);
    free(t);
    return e;
}

esp_err_t tcs34725_read(tcs34725_handle_t t, tcs_raw_t *raw, uint32_t timeout_ms)
{
    int64_t wait_us = t->ready_at_us - esp_timer_get_time();
    if (wait_us > 0) vTaskDelay(pdMS_TO_TICKS((wait_us + 999) / 1000));
    TickType_t start = xTaskGetTickCount();
    for (;;) {
        uint8_t st = 0;
        esp_err_t e = rd(t, REG_STATUS, &st, 1);
        if (e != ESP_OK) return e;
        if (st & ST_AVALID) break;
        if (xTaskGetTickCount() - start > pdMS_TO_TICKS(timeout_ms)) return ESP_ERR_TIMEOUT;
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    uint8_t b[8];
    esp_err_t e = rd(t, REG_CDATAL, b, 8);
    if (e != ESP_OK) return e;
    raw->c = b[0] | (b[1] << 8);
    raw->r = b[2] | (b[3] << 8);
    raw->g = b[4] | (b[5] << 8);
    raw->b = b[6] | (b[7] << 8);
    note_integration_started(t, 0.9f);  // AVALID stays set, so don't re-read the same cycle
    return ESP_OK;
}
