#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "tcs_math.h"

static int near(float a, float b, float tol) { return fabsf(a - b) <= tol; }

int main(void)
{
    assert(near(tcs_integration_ms(0xEB), 50.4f, 0.01f));
    assert(tcs_max_count(0xFF) == 1024 && tcs_max_count(0x00) == 65535);

    // Dark / no data
    tcs_raw_t z = {0, 0, 0, 0};
    tcs_cfg_t cfg = {0xEB, 2};
    assert(tcs_lux(&z, &cfg) == 0.f && tcs_cct(&z) == 0.f);

    // Lux scales linearly with counts and inversely with gain*time
    tcs_raw_t a = {1000, 300, 400, 250};
    tcs_raw_t b = {2000, 600, 800, 500};
    assert(near(tcs_lux(&b, &cfg) / tcs_lux(&a, &cfg), 2.f, 0.01f));
    tcs_cfg_t cfg2 = {0xEB, 3};
    assert(near(tcs_lux(&a, &cfg) / tcs_lux(&a, &cfg2), 60.f / 16.f, 0.01f));

    // Equal-ish RGB should land in a plausible daylight-ish CCT range
    tcs_raw_t w = {3000, 1000, 1000, 1000};
    float cct = tcs_cct(&w);
    assert(cct > 2000.f && cct < 12000.f);

    // Auto-range: saturated steps down, dim steps up, mid-range holds
    bool ch;
    tcs_cfg_t mid = {0xEB, 2};
    tcs_raw_t sat = {60000, 0, 0, 0};
    tcs_cfg_t n = tcs_autorange(&sat, mid, &ch);
    assert(ch && (n.atime != mid.atime || n.gain != mid.gain));
    tcs_raw_t dim = {10, 3, 3, 3};
    n = tcs_autorange(&dim, mid, &ch);
    assert(ch);
    tcs_raw_t ok = {10000, 3500, 3500, 3500};
    n = tcs_autorange(&ok, mid, &ch);
    assert(!ch && n.atime == mid.atime && n.gain == mid.gain);
    // Ends of the ladder don't run off
    tcs_cfg_t lo = {0xFF, 0};
    n = tcs_autorange(&(tcs_raw_t){1024, 0, 0, 0}, lo, &ch);
    assert(!ch);
    tcs_cfg_t hi = {0x00, 3};
    n = tcs_autorange(&(tcs_raw_t){0, 0, 0, 0}, hi, &ch);
    assert(!ch);

    puts("tcs_math: all tests passed");
    return 0;
}
