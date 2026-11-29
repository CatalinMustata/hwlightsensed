// Pure (no ESP-IDF dependency) math for the TCS34725: lux, CCT, auto-ranging.
// Kept separate so it can be unit-tested on the host (see test/host).
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t c, r, g, b;
} tcs_raw_t;

typedef struct {
    uint8_t atime;  // ATIME register value; integration = 2.4 ms * (256 - atime)
    uint8_t gain;   // CONTROL register AGAIN field: 0=1x 1=4x 2=16x 3=60x
} tcs_cfg_t;

float tcs_integration_ms(uint8_t atime);
float tcs_gain_x(uint8_t gain);
// Max raw count reachable at this integration time (digital saturation point).
uint32_t tcs_max_count(uint8_t atime);

// Illuminance estimate (DN40 coefficients). Needs calibration against a
// reference lux meter for the actual enclosure/diffuser. Returns <0 on bad data.
float tcs_lux(const tcs_raw_t *raw, const tcs_cfg_t *cfg);
// Correlated colour temperature in kelvin (McCamy, via DN40 XYZ). Returns 0 if undefined.
float tcs_cct(const tcs_raw_t *raw);

// Auto-range: given the latest reading, returns the config for the next
// integration. `changed` is set true if cfg differs from the current one.
tcs_cfg_t tcs_autorange(const tcs_raw_t *raw, tcs_cfg_t cur, bool *changed);

// Number of sensitivity steps in the auto-range ladder (for tests).
int tcs_ladder_len(void);

#ifdef __cplusplus
}
#endif
