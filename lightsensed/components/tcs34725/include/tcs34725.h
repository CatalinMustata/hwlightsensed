#pragma once
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "tcs_math.h"

typedef struct tcs34725 *tcs34725_handle_t;

// Probes the chip ID, powers it up and applies `cfg`.
esp_err_t tcs34725_init(i2c_master_bus_handle_t bus, tcs_cfg_t cfg, tcs34725_handle_t *out);
esp_err_t tcs34725_set_cfg(tcs34725_handle_t h, tcs_cfg_t cfg);
tcs_cfg_t tcs34725_get_cfg(tcs34725_handle_t h);
// Blocks until a fresh integration is valid, then reads C/R/G/B.
esp_err_t tcs34725_read(tcs34725_handle_t h, tcs_raw_t *raw, uint32_t timeout_ms);
