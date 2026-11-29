idf_component_register(SRCS "main.c" "protocol.c"
                       INCLUDE_DIRS "."
                       REQUIRES tcs34725 esp_driver_i2c esp_driver_gpio esp_timer)
