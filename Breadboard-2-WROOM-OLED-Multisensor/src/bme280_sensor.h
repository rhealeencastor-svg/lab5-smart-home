#pragma once

#include "driver/i2c_master.h"
#include "esp_err.h"

typedef struct {
    float temperature_c;
    float humidity_pct;
} environment_reading_t;

esp_err_t bme280_sensor_init(i2c_master_bus_handle_t bus);
esp_err_t bme280_sensor_read(environment_reading_t *reading);
