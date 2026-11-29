#pragma once
#include <stdint.h>
#include "tcs_math.h"

// Wire protocol v1: newline-delimited JSON, one object per line, on the
// USB-Serial-JTAG port. Lines not starting with '{' (ESP_LOG) must be ignored by hosts.
void proto_hello(const char *fw_version);
void proto_sample(uint32_t t_ms, float lux, float cct, const tcs_raw_t *raw, tcs_cfg_t cfg);
void proto_error(const char *msg);
