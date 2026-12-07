#pragma once
#include <zephyr/test_stub_common.h>

#define GPIO_OUTPUT_INACTIVE 0
int gpio_pin_configure(const struct device *device, uint8_t pin, int flags);
int gpio_pin_set(const struct device *device, uint8_t pin, bool value);
