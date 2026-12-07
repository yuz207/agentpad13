#pragma once
#include <zephyr/test_stub_common.h>

struct i2c_target_config;
struct i2c_target_callbacks {
    int (*write_requested)(struct i2c_target_config *config);
    int (*write_received)(struct i2c_target_config *config, uint8_t value);
    int (*read_requested)(struct i2c_target_config *config, uint8_t *value);
    int (*read_processed)(struct i2c_target_config *config, uint8_t *value);
    int (*stop)(struct i2c_target_config *config);
};
struct i2c_target_config {
    uint8_t address;
    struct i2c_target_callbacks *callbacks;
};

int i2c_target_register(const struct device *device, struct i2c_target_config *config);
