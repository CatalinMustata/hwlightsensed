#include "tcs_math.h"
#include <math.h>

static const float GAIN_X[4] = {1.f, 4.f, 16.f, 60.f};

// Ordered least -> most sensitive. Fast steps first so bright rooms still
// update quickly; slow integration only when it is really dark.
static const tcs_cfg_t LADDER[] = {
    {0xFF, 0}, {0xFF, 1}, {0xF6, 1}, {0xF6, 2}, {0xEB, 2},
    {0xEB, 3}, {0xD5, 3}, {0xC0, 3}, {0x00, 3},
};
#define LADDER_N ((int)(sizeof(LADDER) / sizeof(LADDER[0])))

int tcs_ladder_len(void) { return LADDER_N; }

float tcs_integration_ms(uint8_t atime) { return 2.4f * (256 - atime); }
float tcs_gain_x(uint8_t gain) { return GAIN_X[gain & 3]; }

uint32_t tcs_max_count(uint8_t atime)
{
    uint32_t m = 1024u * (256u - atime);
    return m > 65535u ? 65535u : m;
}

static void ir_corrected(const tcs_raw_t *raw, float *r, float *g, float *b)
{
    float sum = (float)raw->r + raw->g + raw->b;
    float ir = sum > raw->c ? (sum - raw->c) / 2.f : 0.f;
    *r = raw->r - ir;
    *g = raw->g - ir;
    *b = raw->b - ir;
}

float tcs_lux(const tcs_raw_t *raw, const tcs_cfg_t *cfg)
{
    if (raw->c == 0) return 0.f;
    float r, g, b;
    ir_corrected(raw, &r, &g, &b);
    float g1 = 0.136f * r + 1.0f * g - 0.444f * b;
    float cpl = (tcs_integration_ms(cfg->atime) * tcs_gain_x(cfg->gain)) / (1.0f * 310.f);
    float lux = g1 / cpl;
    return lux < 0.f ? 0.f : lux;
}

float tcs_cct(const tcs_raw_t *raw)
{
    if (raw->c == 0) return 0.f;
    float r = raw->r, g = raw->g, b = raw->b;
    float X = -0.14282f * r + 1.54924f * g - 0.95641f * b;
    float Y = -0.32466f * r + 1.57837f * g - 0.73191f * b;
    float Z = -0.68202f * r + 0.77073f * g + 0.56332f * b;
    float s = X + Y + Z;
    if (s <= 0.f) return 0.f;
    float xc = X / s, yc = Y / s;
    if (fabsf(0.1858f - yc) < 1e-6f) return 0.f;
    float n = (xc - 0.3320f) / (0.1858f - yc);
    float cct = 449.f * n * n * n + 3525.f * n * n + 6823.3f * n + 5520.33f;
    return cct > 0.f ? cct : 0.f;
}

static int ladder_index(tcs_cfg_t cur)
{
    for (int i = 0; i < LADDER_N; i++)
        if (LADDER[i].atime == cur.atime && LADDER[i].gain == cur.gain) return i;
    return LADDER_N / 2;  // unknown config: snap to the middle
}

tcs_cfg_t tcs_autorange(const tcs_raw_t *raw, tcs_cfg_t cur, bool *changed)
{
    int i = ladder_index(cur);
    int next = i;
    uint32_t maxc = tcs_max_count(cur.atime);
    if (raw->c >= maxc * 9u / 10u) {
        next = i > 0 ? i - 1 : i;                 // near saturation: less sensitive
    } else if (raw->c < maxc / 16u) {
        next = i < LADDER_N - 1 ? i + 1 : i;      // under ~6%: more sensitive
    }
    if (changed) *changed = (next != i) || (LADDER[i].atime != cur.atime) || (LADDER[i].gain != cur.gain);
    return LADDER[next];
}
