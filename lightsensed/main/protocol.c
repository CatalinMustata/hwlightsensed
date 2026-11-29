#include "protocol.h"
#include <stdio.h>

void proto_hello(const char *fw)
{
    printf("{\"v\":1,\"type\":\"hello\",\"fw\":\"%s\",\"sensor\":\"tcs34725\"}\n", fw);
}

void proto_sample(uint32_t t_ms, float lux, float cct, const tcs_raw_t *raw, tcs_cfg_t cfg)
{
    printf("{\"v\":1,\"type\":\"sample\",\"t\":%lu,\"lux\":%.2f,\"cct\":%.0f,"
           "\"c\":%u,\"r\":%u,\"g\":%u,\"b\":%u,\"gain\":%u,\"it\":%.1f}\n",
           (unsigned long)t_ms, lux, cct, raw->c, raw->r, raw->g, raw->b,
           (unsigned)tcs_gain_x(cfg.gain), tcs_integration_ms(cfg.atime));
}

void proto_error(const char *msg)
{
    printf("{\"v\":1,\"type\":\"error\",\"msg\":\"%s\"}\n", msg);
}
