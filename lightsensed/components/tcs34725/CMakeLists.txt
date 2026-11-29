idf_component_register(SRCS "tcs34725.c" "tcs_math.c"
                       INCLUDE_DIRS "include"
                       REQUIRES esp_driver_i2c esp_timer)
