// SPDX-License-Identifier: GPL-2.0-or-later
#include "agentpad_wireless.h"
#include "agentpad_hid_report_map.h"

#include <stdio.h>
#include <string.h>

#ifdef __ZEPHYR__
#include <zephyr/ztest.h>
#endif

static unsigned checks;
static const unsigned char hid_report_map[] = {AP_HID_REPORT_MAP_BYTES};

#define CHECK(expr) do {                                                        \
    ++checks;                                                                  \
    if (!(expr)) {                                                             \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);       \
        return 1;                                                              \
    }                                                                          \
} while (0)

static int check_hid_report_lengths(void) {
    unsigned report_size = 0;
    unsigned report_count = 0;
    unsigned report_id = 0;
    unsigned bits[AP_REPORT_JOYSTICK + 1] = {0};

    for (size_t i = 0; i < sizeof(hid_report_map);) {
        unsigned prefix = hid_report_map[i++];
        CHECK(prefix != 0xfe); /* This descriptor deliberately uses short items only. */
        unsigned size = prefix & 3u;
        size = size == 3u ? 4u : size;
        CHECK(i + size <= sizeof(hid_report_map));
        unsigned value = 0;
        for (unsigned byte = 0; byte < size; ++byte) value |= hid_report_map[i + byte] << (8u * byte);
        i += size;

        unsigned type = (prefix >> 2u) & 3u;
        unsigned tag = prefix >> 4u;
        if (type == 1u && tag == 7u) report_size = value;
        if (type == 1u && tag == 8u) report_id = value;
        if (type == 1u && tag == 9u) report_count = value;
        if (type == 0u && tag == 8u) {
            CHECK(report_id >= AP_REPORT_KEYBOARD && report_id <= AP_REPORT_JOYSTICK);
            bits[report_id] += report_size * report_count;
        }
    }

    for (unsigned kind = AP_REPORT_KEYBOARD; kind <= AP_REPORT_JOYSTICK; ++kind) {
        CHECK(bits[kind] % 8u == 0u);
        CHECK(bits[kind] / 8u == ap_report_expected_length((ap_report_kind_t)kind));
    }
    return 0;
}

static int run_wireless_checks(void) {
    CHECK(check_hid_report_lengths() == 0);
    ap_main_state_t state = {0};
    ap_main_inputs_t in = {
        .usb = AP_USB_OFF,
        .main_oled_budget_ma = 330,
        .nrf_ready = false,
    };

    /* Detached/battery-only boot: no charging and no transport until nRF ready. */
    ap_main_step_t step = ap_main_step(&state, &in);
    CHECK(!step.outputs.chg_en);
    CHECK(step.outputs.transport == AP_TRANSPORT_NONE);

    /* Dead-pack bootstrap: charging is independent of attachment/nRF readiness. */
    in.usb = AP_USB_CONFIGURED_500MA;
    step = ap_main_step(&state, &in);
    CHECK(step.outputs.chg_en);
    CHECK(step.outputs.transport == AP_TRANSPORT_USB);
    CHECK(step.release_transport == AP_TRANSPORT_NONE);

    /* A ready base always wins, including while USB remains configured. */
    in.nrf_ready = true;
    step = ap_main_step(&state, &in);
    CHECK(step.outputs.chg_en);
    CHECK(step.outputs.transport == AP_TRANSPORT_BLE);
    CHECK(step.release_transport == AP_TRANSPORT_USB);

    /* Detach/not-ready releases BLE before falling back to configured USB. */
    in.nrf_ready = false;
    step = ap_main_step(&state, &in);
    CHECK(step.outputs.transport == AP_TRANSPORT_USB);
    CHECK(step.release_transport == AP_TRANSPORT_BLE);

    /* USB suspend/deconfiguration disables charging and USB transport. */
    in.usb = AP_USB_SUSPENDED;
    step = ap_main_step(&state, &in);
    CHECK(!step.outputs.chg_en);
    CHECK(step.outputs.transport == AP_TRANSPORT_NONE);
    CHECK(step.release_transport == AP_TRANSPORT_USB);
    in.usb = AP_USB_OFF;
    CHECK(!ap_charge_allowed(&in));

    /* The 330 mA contract is inclusive and fails closed one mA above it. */
    in.usb = AP_USB_CONFIGURED_500MA;
    in.main_oled_budget_ma = 330;
    CHECK(ap_charge_allowed(&in));
    in.main_oled_budget_ma = 331;
    CHECK(!ap_charge_allowed(&in));

    /* VDDH cannot be reported as cell voltage while USB5_DOWN is active. */
    CHECK(ap_battery_band(4400, true) == AP_BATTERY_UNKNOWN);
    CHECK(ap_battery_band(3299, false) == AP_BATTERY_CRITICAL);
    CHECK(ap_battery_band(3300, false) == AP_BATTERY_LOW);
    CHECK(ap_battery_band(3600, false) == AP_BATTERY_MEDIUM);
    CHECK(ap_battery_band(3900, false) == AP_BATTERY_HIGH);

    /* Boost latches off at cutoff, ignores cell rebound, and recovers on charge. */
    ap_aux_power_state_t aux = {0};
    CHECK(!ap_aux_power_step(&aux, 4200, false, false));
    CHECK(ap_aux_power_step(&aux, AP_AUX_RECOVERY_MV, true, false));
    CHECK(!ap_aux_power_step(&aux, AP_AUX_CUTOFF_MV - 1u, true, false));
    CHECK(!ap_aux_power_step(&aux, AP_AUX_RECOVERY_MV + 300u, true, false));
    CHECK(!ap_aux_power_step(&aux, AP_AUX_RECOVERY_MV, true, false));
    CHECK(ap_aux_power_step(&aux, AP_AUX_RECOVERY_MV, true, true));
    CHECK(!ap_aux_power_step(&aux, 4200, false, false));

    ap_status_t status = {.flags = AP_STATUS_READY | AP_STATUS_PWR_EN};
    CHECK(ap_status_ready(&status));
    status.flags = 0;
    CHECK(!ap_status_ready(&status));

    ap_report_t report = {.kind = AP_REPORT_KEYBOARD, .length = AP_REPORT_KEYBOARD_BYTES};
    CHECK(ap_report_valid(&report));
    report.length = AP_REPORT_KEYBOARD_BYTES - 1;
    CHECK(!ap_report_valid(&report));
    report.length = 0;
    report.kind = 0;
    CHECK(!ap_report_valid(&report));

    /* The production QMK adapter strips shared-endpoint report IDs exactly once. */
    const unsigned char qmk_keyboard[] = {1, 0, 4, 5, 0, 0, 0, 0};
    CHECK(ap_report_from_qmk(AP_REPORT_KEYBOARD, qmk_keyboard,
                             sizeof(qmk_keyboard), false, &report));
    CHECK(report.length == AP_REPORT_KEYBOARD_BYTES && report.data[0] == 1 &&
          report.data[2] == 4);
    const unsigned char qmk_extra[] = {3, 0x34, 0x12};
    CHECK(ap_report_from_qmk(AP_REPORT_CONSUMER, qmk_extra,
                             sizeof(qmk_extra), true, &report));
    CHECK(report.length == AP_REPORT_CONSUMER_BYTES && report.data[0] == 0x34 &&
          report.data[1] == 0x12);
    const unsigned char qmk_mouse[] = {5, 1, 2, 3, 4, 5};
    CHECK(ap_report_from_qmk(AP_REPORT_MOUSE, qmk_mouse,
                             sizeof(qmk_mouse), true, &report));
    CHECK(report.length == AP_REPORT_MOUSE_BYTES && report.data[0] == 1 &&
          report.data[4] == 5);
    const unsigned char qmk_joystick[] = {6, 0x01, 0xfe, 0xff, 0x01};
    CHECK(ap_report_from_qmk(AP_REPORT_JOYSTICK, qmk_joystick,
                             sizeof(qmk_joystick), true, &report));
    CHECK(report.length == AP_REPORT_JOYSTICK_BYTES && report.data[0] == 0x01 &&
          report.data[3] == 0x01);
    CHECK(!ap_report_from_qmk(AP_REPORT_MOUSE, qmk_mouse,
                              sizeof(qmk_mouse) - 1u, true, &report));

    printf("PASS: %u production-core functional checks\n", checks);
    return 0;
}

#ifdef __ZEPHYR__
ZTEST(agentpad_wireless, test_production_core) {
    zassert_ok(run_wireless_checks());
}

ZTEST_SUITE(agentpad_wireless, NULL, NULL, NULL, NULL, NULL);
#else
int main(void) {
    return run_wireless_checks();
}
#endif
