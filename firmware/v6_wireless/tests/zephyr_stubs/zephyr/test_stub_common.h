#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ARG_UNUSED(x) (void)(x)
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

struct device { int dummy; };
extern struct device mock_device;

#define DT_NODELABEL(x) x
#define DT_PATH(x) x
#define DEVICE_DT_GET(node) (&mock_device)

bool device_is_ready(const struct device *device);
