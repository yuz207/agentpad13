// SPDX-License-Identifier: GPL-2.0-or-later
/* Host emulation of the actual nRF52840 I2C target adapter with Zephyr APIs mocked. */
#include "agentpad_wireless.h"

#include <stdio.h>
#include <string.h>

#define main agentpad_nrf_target_main
#include "../nrf52840/src/main.c"
#undef main

static unsigned checks;
#define CHECK(expr) do {                                                        \
    ++checks;                                                                  \
    if (!(expr)) {                                                             \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);       \
        return 1;                                                              \
    }                                                                          \
} while (0)

struct device mock_device;
static bool mock_connected;
static int16_t mock_adc_raw;
static ap_report_t mock_queue[16];
static unsigned mock_queue_count;

bool device_is_ready(const struct device *device) { return device == &mock_device; }
bool adc_is_ready_dt(const struct adc_dt_spec *spec) { (void)spec; return true; }
int adc_channel_setup_dt(const struct adc_dt_spec *spec) { (void)spec; return 0; }
int adc_sequence_init_dt(const struct adc_dt_spec *spec, struct adc_sequence *sequence) {
    (void)spec; (void)sequence; return 0;
}
int adc_read_dt(const struct adc_dt_spec *spec, struct adc_sequence *sequence) {
    (void)spec;
    if (sequence->buffer_size != sizeof(mock_adc_raw)) return -1;
    memcpy(sequence->buffer, &mock_adc_raw, sizeof(mock_adc_raw));
    return 0;
}
int adc_raw_to_millivolts_dt(const struct adc_dt_spec *spec, int32_t *value) {
    (void)spec; return value ? 0 : -1;
}
int gpio_pin_configure(const struct device *device, uint8_t pin, int flags) {
    (void)device; (void)pin; (void)flags; return 0;
}
int gpio_pin_set(const struct device *device, uint8_t pin, bool value) {
    (void)device; (void)pin; (void)value; return 0;
}
int i2c_target_register(const struct device *device, struct i2c_target_config *config) {
    return device == &mock_device && config == &target_config ? 0 : -1;
}
int k_msgq_put(struct k_msgq *queue, const void *data, int timeout) {
    (void)queue; (void)timeout;
    if (mock_queue_count >= ARRAY_SIZE(mock_queue)) return -1;
    mock_queue[mock_queue_count++] = *(const ap_report_t *)data;
    return 0;
}
int k_msgq_get(struct k_msgq *queue, void *data, int timeout) {
    (void)queue; (void)data; (void)timeout; return -1;
}
void k_sleep(int milliseconds) { (void)milliseconds; }
int settings_load(void) { return 0; }
int bt_enable(void *callback) { (void)callback; return 0; }
int bt_le_adv_start(const void *parameters, const struct bt_data *advertising,
                    size_t advertising_length, const struct bt_data *scan_response,
                    size_t scan_response_length) {
    (void)parameters; (void)advertising; (void)advertising_length;
    (void)scan_response; (void)scan_response_length; return 0;
}
int ap_hid_service_init(void) { return 0; }
bool ap_hid_connected(void) { return mock_connected; }
int ap_hid_send(const ap_report_t *report) { return ap_report_valid(report) ? 0 : -1; }

static int write_frame(const uint8_t *frame, size_t length) {
    CHECK(write_requested(&target_config) == 0);
    for (size_t i = 0; i < length; ++i)
        CHECK(write_received(&target_config, frame[i]) == 0);
    CHECK(stopped(&target_config) == 0);
    return 0;
}

int main(void) {
    CHECK(target_config.address == AP_NRF_I2C_ADDRESS_7BIT);

    /* Status reads expose readiness, BLE link, boost state, and battery band. */
    firmware_ready = true;
    mock_connected = true;
    pwr_en = true;
    band = AP_BATTERY_MEDIUM;
    const uint8_t select_status[] = {AP_REG_STATUS};
    CHECK(write_frame(select_status, sizeof(select_status)) == 0);
    uint8_t value = 0;
    CHECK(read_requested(&target_config, &value) == 0);
    CHECK(value == (AP_STATUS_READY | AP_STATUS_BLE_CONNECTED |
                    AP_STATUS_PWR_EN | AP_STATUS_BATTERY_VALID));
    CHECK(read_processed(&target_config, &value) == 0);
    CHECK(value == AP_BATTERY_MEDIUM);

    /* Context is accepted only as one exact byte and fails closed by default. */
    context_valid = false;
    const uint8_t context_on[] = {AP_REG_CONTEXT, AP_CONTEXT_USB5_DOWN_ACTIVE};
    CHECK(write_frame(context_on, sizeof(context_on)) == 0);
    CHECK(context_valid && context_flags == AP_CONTEXT_USB5_DOWN_ACTIVE);
    context_valid = false;
    const uint8_t malformed_context[] = {AP_REG_CONTEXT, 1u, 2u};
    CHECK(write_frame(malformed_context, sizeof(malformed_context)) == 0);
    CHECK(!context_valid);

    /* Every actual RP wire-report shape is accepted; malformed shapes are dropped. */
    for (uint8_t kind = AP_REPORT_KEYBOARD; kind <= AP_REPORT_JOYSTICK; ++kind) {
        uint8_t length = ap_report_expected_length((ap_report_kind_t)kind);
        uint8_t frame[3 + AP_REPORT_DATA_MAX] = {AP_REG_REPORT, kind, length};
        for (uint8_t i = 0; i < length; ++i) frame[3 + i] = (uint8_t)(kind * 16u + i);
        CHECK(write_frame(frame, (size_t)(3u + length)) == 0);
    }
    CHECK(mock_queue_count == 6u);
    for (uint8_t kind = AP_REPORT_KEYBOARD; kind <= AP_REPORT_JOYSTICK; ++kind) {
        const ap_report_t *report = &mock_queue[kind - 1u];
        CHECK(report->kind == (ap_report_kind_t)kind);
        CHECK(report->length == ap_report_expected_length((ap_report_kind_t)kind));
        CHECK(report->data[0] == (uint8_t)(kind * 16u));
        CHECK(ap_hid_send(report) == 0);
    }
    const uint8_t bad_length[] = {AP_REG_REPORT, AP_REPORT_KEYBOARD, 7u, 0,0,0,0,0,0,0};
    CHECK(write_frame(bad_length, sizeof(bad_length)) == 0);
    CHECK(mock_queue_count == 6u);

    /* The production ADC adapter returns the actual VDDHDIV5 reading times five. */
    mock_adc_raw = 720;
    CHECK(read_vddh_mv() == 3600u);
    mock_adc_raw = -1;
    CHECK(read_vddh_mv() == 0u);

    /* Production cutoff policy: latch, no rebound restart, confirmed-charge recovery. */
    ap_aux_power_state_t power = {0};
    CHECK(ap_aux_power_step(&power, 3600u, true, false));
    CHECK(!ap_aux_power_step(&power, 3299u, true, false));
    CHECK(!ap_aux_power_step(&power, 3900u, true, false));
    CHECK(ap_aux_power_step(&power, 3600u, true, true));

    printf("PASS: %u actual-nRF-adapter emulation checks\n", checks);
    return 0;
}
