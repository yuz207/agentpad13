#pragma once
#include <zephyr/test_stub_common.h>

struct bt_data { int dummy; };
#define BT_DATA_BYTES(...) {.dummy = 0}
#define BT_DATA_FLAGS 0
#define BT_LE_AD_GENERAL 0
#define BT_LE_AD_NO_BREDR 0
#define BT_DATA_UUID16_ALL 0
#define BT_UUID_16_ENCODE(x) 0
#define BT_UUID_HIDS_VAL 0
#define BT_LE_ADV_CONN_FAST_1 NULL

int bt_enable(void *callback);
int bt_le_adv_start(const void *parameters, const struct bt_data *ad,
                    size_t ad_length, const struct bt_data *sd, size_t sd_length);
