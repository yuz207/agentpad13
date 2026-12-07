// SPDX-License-Identifier: Apache-2.0
#include "agentpad_wireless.h"
#include "hid_service.h"

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/device.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/settings/settings.h>

#include <string.h>
#include <errno.h>

#define PWR_EN_PIN 6
#define RX_MAX (3 + AP_REPORT_DATA_MAX)

static const struct device *const i2c_target = DEVICE_DT_GET(DT_NODELABEL(i2c0));
static const struct device *const gpio0 = DEVICE_DT_GET(DT_NODELABEL(gpio0));
static const struct adc_dt_spec vddh_adc = ADC_DT_SPEC_GET(DT_PATH(zephyr_user));

K_MSGQ_DEFINE(report_queue, sizeof(ap_report_t), 8, 4);
static uint8_t rx[RX_MAX];
static uint8_t rx_len;
static uint8_t selected_reg;
static uint8_t read_index;
static volatile uint8_t context_flags = AP_CONTEXT_USB5_DOWN_ACTIVE;
static volatile bool context_valid;
static volatile bool firmware_ready;
static volatile bool pwr_en;
static volatile ap_battery_band_t band = AP_BATTERY_UNKNOWN;
static ap_aux_power_state_t aux_power;

static uint16_t read_vddh_mv(void) {
    int16_t raw = 0;
    struct adc_sequence sequence = {.buffer = &raw, .buffer_size = sizeof(raw)};
    if (adc_sequence_init_dt(&vddh_adc, &sequence) || adc_read_dt(&vddh_adc, &sequence)) return 0;
    int32_t mv = raw;
    if (adc_raw_to_millivolts_dt(&vddh_adc, &mv)) return 0;
    return mv > 0 ? (uint16_t)(mv * 5) : 0;
}

static uint8_t status_byte(void) {
    uint8_t flags = firmware_ready ? AP_STATUS_READY : 0;
    if (ap_hid_connected()) flags |= AP_STATUS_BLE_CONNECTED;
    if (pwr_en) flags |= AP_STATUS_PWR_EN;
    if (band != AP_BATTERY_UNKNOWN && band != AP_BATTERY_CRITICAL) flags |= AP_STATUS_BATTERY_VALID;
    return flags;
}

static int write_requested(struct i2c_target_config *cfg) { ARG_UNUSED(cfg); rx_len = 0; return 0; }
static int write_received(struct i2c_target_config *cfg, uint8_t value) {
    ARG_UNUSED(cfg);
    if (rx_len >= sizeof(rx)) return -ENOMEM;
    if (rx_len == 0u) selected_reg = value; /* needed before repeated-start reads */
    rx[rx_len++] = value;
    return 0;
}
static int read_requested(struct i2c_target_config *cfg, uint8_t *value) {
    ARG_UNUSED(cfg); read_index = 0;
    *value = selected_reg == AP_REG_STATUS ? status_byte() : 0;
    return 0;
}
static int read_processed(struct i2c_target_config *cfg, uint8_t *value) {
    ARG_UNUSED(cfg); ++read_index;
    *value = selected_reg == AP_REG_STATUS && read_index == 1 ? (uint8_t)band : 0;
    return 0;
}
static int stopped(struct i2c_target_config *cfg) {
    ARG_UNUSED(cfg);
    if (!rx_len) return 0;
    selected_reg = rx[0];
    if (selected_reg == AP_REG_CONTEXT && rx_len == 2) {
        context_flags = rx[1] & AP_CONTEXT_USB5_DOWN_ACTIVE;
        context_valid = true;
    } else if (selected_reg == AP_REG_REPORT && rx_len >= 3 && rx[2] <= AP_REPORT_DATA_MAX &&
               rx_len == (uint8_t)(3 + rx[2])) {
        ap_report_t report = {.kind = (ap_report_kind_t)rx[1], .length = rx[2]};
        memcpy(report.data, rx + 3, report.length);
        if (ap_report_valid(&report)) (void)k_msgq_put(&report_queue, &report, K_NO_WAIT);
    }
    return 0;
}

static struct i2c_target_callbacks target_callbacks = {
    .write_requested = write_requested, .write_received = write_received,
    .read_requested = read_requested, .read_processed = read_processed, .stop = stopped,
};
static struct i2c_target_config target_config = {
    .address = AP_NRF_I2C_ADDRESS_7BIT, .callbacks = &target_callbacks,
};

static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
    BT_DATA_BYTES(BT_DATA_UUID16_ALL, BT_UUID_16_ENCODE(BT_UUID_HIDS_VAL)),
};

int main(void) {
    if (!device_is_ready(gpio0) || !adc_is_ready_dt(&vddh_adc) || !device_is_ready(i2c_target)) return 1;
    if (gpio_pin_configure(gpio0, PWR_EN_PIN, GPIO_OUTPUT_INACTIVE)) return 1;
    if (adc_channel_setup_dt(&vddh_adc)) return 1;
    if (bt_enable(NULL) || ap_hid_service_init() || settings_load()) return 1;
    if (i2c_target_register(i2c_target, &target_config)) return 1;
    if (bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad), NULL, 0)) return 1;
    firmware_ready = true;

    for (;;) {
        uint16_t vddh_mv = read_vddh_mv();
        bool usb5_down_confirmed = context_valid &&
            (context_flags & AP_CONTEXT_USB5_DOWN_ACTIVE) != 0;
        bool allow = ap_aux_power_step(&aux_power, vddh_mv, firmware_ready,
                                       usb5_down_confirmed);
        if (allow != pwr_en) { pwr_en = allow; gpio_pin_set(gpio0, PWR_EN_PIN, allow); }
        band = ap_battery_band(vddh_mv, !context_valid || usb5_down_confirmed);

        ap_report_t report;
        while (k_msgq_get(&report_queue, &report, K_NO_WAIT) == 0) (void)ap_hid_send(&report);
        k_sleep(K_MSEC(50));
    }
}
