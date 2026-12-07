// SPDX-License-Identifier: GPL-2.0-or-later
/* Thin QMK binding. The policy it executes lives in common/agentpad_wireless.c. */
#include "agentpad_wireless.h"

#include "gpio.h"
#include "host.h"
#include "host_driver.h"
#include "i2c_master.h"
#include "report.h"
#include "timer.h"
#include "usb_device_state.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(report_keyboard_t) == AP_REPORT_KEYBOARD_BYTES,
               "BLE keyboard report must match pinned QMK");
_Static_assert(offsetof(report_keyboard_t, mods) == 0u &&
                   offsetof(report_keyboard_t, reserved) == 1u &&
                   offsetof(report_keyboard_t, keys) == 2u,
               "pinned QMK keyboard layout changed");
#ifdef NKRO_ENABLE
_Static_assert(sizeof(report_nkro_t) == AP_REPORT_NKRO_BYTES + 1u,
               "BLE NKRO report strips only pinned QMK report_id");
_Static_assert(offsetof(report_nkro_t, report_id) == 0u &&
                   offsetof(report_nkro_t, mods) == 1u &&
                   offsetof(report_nkro_t, bits) == 2u,
               "pinned QMK NKRO layout changed");
#endif
_Static_assert(sizeof(report_extra_t) == AP_REPORT_CONSUMER_BYTES + 1u,
               "BLE extra report strips only pinned QMK report_id");
_Static_assert(offsetof(report_extra_t, report_id) == 0u &&
                   offsetof(report_extra_t, usage) == 1u,
               "pinned QMK extra-report layout changed");
_Static_assert(sizeof(report_mouse_t) == AP_REPORT_MOUSE_BYTES + 1u,
               "BLE mouse report strips only pinned QMK report_id");
_Static_assert(offsetof(report_mouse_t, report_id) == 0u &&
                   offsetof(report_mouse_t, buttons) == 1u &&
                   offsetof(report_mouse_t, x) == 2u &&
                   offsetof(report_mouse_t, y) == 3u &&
                   offsetof(report_mouse_t, v) == 4u &&
                   offsetof(report_mouse_t, h) == 5u,
               "pinned QMK mouse layout changed");
#ifdef JOYSTICK_ENABLE
_Static_assert(sizeof(report_joystick_t) == AP_REPORT_JOYSTICK_BYTES + 1u,
               "BLE joystick report strips only pinned QMK report_id");
_Static_assert(offsetof(report_joystick_t, report_id) == 0u &&
                   offsetof(report_joystick_t, axes) == 1u,
               "pinned QMK joystick layout changed");
#endif

#define AP_CHG_EN_PIN GP24
#define AP_I2C_TIMEOUT_MS 3u
#define AP_STATUS_POLL_MS 25u

static ap_main_state_t wireless_state;
static ap_usb_state_t usb_state = AP_USB_OFF;
static host_driver_t *usb_driver;
static uint16_t last_poll;

static report_keyboard_t last_keyboard;
#ifdef NKRO_ENABLE
static report_nkro_t last_nkro = {.report_id = REPORT_ID_NKRO};
#endif
static report_mouse_t last_mouse = {.report_id = REPORT_ID_MOUSE};
static report_extra_t last_consumer = {.report_id = REPORT_ID_CONSUMER};
static report_extra_t last_system = {.report_id = REPORT_ID_SYSTEM};
#ifdef JOYSTICK_ENABLE
static report_joystick_t last_joystick = {.report_id = REPORT_ID_JOYSTICK};
#endif

static uint8_t bridge_leds(void);
static void bridge_keyboard(report_keyboard_t *report);
#ifdef NKRO_ENABLE
static void bridge_nkro(report_nkro_t *report);
#endif
static void bridge_mouse(report_mouse_t *report);
static void bridge_extra(report_extra_t *report);
#ifdef RAW_ENABLE
static void bridge_raw(uint8_t *data, uint8_t length);
#endif

static host_driver_t bridge_driver = {
    .keyboard_leds = bridge_leds,
    .send_keyboard = bridge_keyboard,
#ifdef NKRO_ENABLE
    .send_nkro = bridge_nkro,
#else
    .send_nkro = NULL,
#endif
    .send_mouse = bridge_mouse,
    .send_extra = bridge_extra,
#ifdef RAW_ENABLE
    .send_raw_hid = bridge_raw,
#endif
};

static void install_bridge_driver(void) {
    host_driver_t *current = host_get_driver();
    if (current != &bridge_driver && current != NULL) {
        usb_driver = current;
        host_set_driver(&bridge_driver);
    }
}

static bool send_ble(ap_report_kind_t kind, const void *data, uint8_t length) {
    ap_report_t report;
    bool has_report_id = kind != AP_REPORT_KEYBOARD;
    if (!ap_report_from_qmk(kind, data, length, has_report_id, &report)) {
        return false;
    }
    uint8_t frame[2 + AP_REPORT_DATA_MAX] = {(uint8_t)kind, report.length};
    memcpy(frame + 2, report.data, report.length);
    return i2c_write_register(AP_NRF_QMK_I2C_ADDRESS, AP_REG_REPORT, frame,
                              (uint16_t)(report.length + 2u), AP_I2C_TIMEOUT_MS) ==
           I2C_STATUS_SUCCESS;
}

static void send_keyboard_to(ap_transport_t transport, report_keyboard_t *report) {
    if (transport == AP_TRANSPORT_BLE) {
        (void)send_ble(AP_REPORT_KEYBOARD, report, sizeof(*report));
    } else if (transport == AP_TRANSPORT_USB && usb_driver && usb_driver->send_keyboard) {
        usb_driver->send_keyboard(report);
    }
}

#ifdef NKRO_ENABLE
static void send_nkro_to(ap_transport_t transport, report_nkro_t *report) {
    if (transport == AP_TRANSPORT_BLE) {
        (void)send_ble(AP_REPORT_NKRO, report, sizeof(*report));
    } else if (transport == AP_TRANSPORT_USB && usb_driver && usb_driver->send_nkro) {
        usb_driver->send_nkro(report);
    }
}
#endif

static void send_mouse_to(ap_transport_t transport, report_mouse_t *report) {
    if (transport == AP_TRANSPORT_BLE) {
        (void)send_ble(AP_REPORT_MOUSE, report, sizeof(*report));
    } else if (transport == AP_TRANSPORT_USB && usb_driver && usb_driver->send_mouse) {
        usb_driver->send_mouse(report);
    }
}

static void send_extra_to(ap_transport_t transport, report_extra_t *report) {
    ap_report_kind_t kind = report->report_id == REPORT_ID_CONSUMER
                                ? AP_REPORT_CONSUMER
                                : AP_REPORT_SYSTEM;
    if (transport == AP_TRANSPORT_BLE) {
        (void)send_ble(kind, report, sizeof(*report));
    } else if (transport == AP_TRANSPORT_USB && usb_driver && usb_driver->send_extra) {
        usb_driver->send_extra(report);
    }
}

#ifdef JOYSTICK_ENABLE
static void send_joystick_to(ap_transport_t transport, report_joystick_t *report) {
    if (transport == AP_TRANSPORT_BLE) {
        (void)send_ble(AP_REPORT_JOYSTICK, report, sizeof(*report));
    } else if (transport == AP_TRANSPORT_USB) {
        send_joystick(report);
    }
}

/* The v6 build stages one exact QMK host.c call-site to this narrow hook. */
void agentpad_v6_send_joystick(report_joystick_t *report) {
    last_joystick = *report;
    send_joystick_to(wireless_state.active_transport, report);
}
#endif

static void release_transport(ap_transport_t transport) {
    if (transport == AP_TRANSPORT_NONE) {
        return;
    }
    report_keyboard_t keyboard = {0};
    report_mouse_t mouse = {.report_id = REPORT_ID_MOUSE};
    report_extra_t extra = {.report_id = REPORT_ID_CONSUMER, .usage = 0};
    send_keyboard_to(transport, &keyboard);
#ifdef NKRO_ENABLE
    report_nkro_t nkro = {.report_id = REPORT_ID_NKRO};
    send_nkro_to(transport, &nkro);
#endif
    send_mouse_to(transport, &mouse);
    send_extra_to(transport, &extra);
    extra.report_id = REPORT_ID_SYSTEM;
    send_extra_to(transport, &extra);
#ifdef JOYSTICK_ENABLE
    report_joystick_t joystick = {.report_id = REPORT_ID_JOYSTICK};
    send_joystick_to(transport, &joystick);
#endif
}

static void resend_current(ap_transport_t transport) {
    if (transport == AP_TRANSPORT_NONE) {
        return;
    }
    send_keyboard_to(transport, &last_keyboard);
#ifdef NKRO_ENABLE
    send_nkro_to(transport, &last_nkro);
#endif
    send_mouse_to(transport, &last_mouse);
    send_extra_to(transport, &last_consumer);
    send_extra_to(transport, &last_system);
#ifdef JOYSTICK_ENABLE
    send_joystick_to(transport, &last_joystick);
#endif
}

static bool read_nrf_ready(void) {
    uint8_t wire[2] = {0};
    if (i2c_read_register(AP_NRF_QMK_I2C_ADDRESS, AP_REG_STATUS, wire, sizeof(wire),
                          AP_I2C_TIMEOUT_MS) != I2C_STATUS_SUCCESS) {
        return false;
    }
    ap_status_t status = {.flags = wire[0], .battery_band = (ap_battery_band_t)wire[1]};
    return ap_status_ready(&status);
}

static void service_wireless(void) {
    ap_main_inputs_t inputs = {
        .usb = usb_state,
        /* v6's build-time RGB cap includes the OLED in this proven bound. */
        .main_oled_budget_ma = AP_MAIN_OLED_CHARGE_BUDGET_MA,
        .nrf_ready = read_nrf_ready(),
    };
    ap_transport_t previous_transport = wireless_state.active_transport;
    ap_main_step_t step = ap_main_step(&wireless_state, &inputs);
    gpio_write_pin(AP_CHG_EN_PIN, step.outputs.chg_en);

    uint8_t context = step.outputs.chg_en ? AP_CONTEXT_USB5_DOWN_ACTIVE : 0u;
    (void)i2c_write_register(AP_NRF_QMK_I2C_ADDRESS, AP_REG_CONTEXT, &context, 1,
                             AP_I2C_TIMEOUT_MS);
    if (step.release_transport != AP_TRANSPORT_NONE) {
        release_transport(step.release_transport);
    }
    if (previous_transport != step.outputs.transport) {
        resend_current(step.outputs.transport);
    }
}

void keyboard_pre_init_user(void) {
    gpio_set_pin_output(AP_CHG_EN_PIN);
    gpio_write_pin_low(AP_CHG_EN_PIN);
}

void keyboard_post_init_user(void) {
    i2c_init();
    service_wireless();
}

void matrix_scan_user(void) {
    /* protocol_post_init() installs ChibiOS after keyboard_post_init_user(). */
    install_bridge_driver();
    if (timer_elapsed(last_poll) >= AP_STATUS_POLL_MS) {
        last_poll = timer_read();
        service_wireless();
    }
}

void notify_usb_device_state_change_user(struct usb_device_state state) {
    if (state.configure_state == USB_DEVICE_STATE_CONFIGURED) {
        usb_state = AP_USB_CONFIGURED_500MA;
    } else if (state.configure_state == USB_DEVICE_STATE_SUSPEND) {
        usb_state = AP_USB_SUSPENDED;
    } else {
        usb_state = AP_USB_OFF;
    }
    ap_main_inputs_t inputs = {
        .usb = usb_state,
        .main_oled_budget_ma = AP_MAIN_OLED_CHARGE_BUDGET_MA,
        .nrf_ready = wireless_state.active_transport == AP_TRANSPORT_BLE,
    };
    gpio_write_pin(AP_CHG_EN_PIN, ap_charge_allowed(&inputs));
}

static uint8_t bridge_leds(void) {
    return usb_driver && usb_driver->keyboard_leds ? usb_driver->keyboard_leds() : 0;
}

static void bridge_keyboard(report_keyboard_t *report) {
    last_keyboard = *report;
    send_keyboard_to(wireless_state.active_transport, report);
}

#ifdef NKRO_ENABLE
static void bridge_nkro(report_nkro_t *report) {
    last_nkro = *report;
    send_nkro_to(wireless_state.active_transport, report);
}
#endif

static void bridge_mouse(report_mouse_t *report) {
    last_mouse = *report;
    send_mouse_to(wireless_state.active_transport, report);
}

static void bridge_extra(report_extra_t *report) {
    if (report->report_id == REPORT_ID_CONSUMER) {
        last_consumer = *report;
    } else {
        last_system = *report;
    }
    send_extra_to(wireless_state.active_transport, report);
}

#ifdef RAW_ENABLE
static void bridge_raw(uint8_t *data, uint8_t length) {
    /* Raw HID remains a USB management channel; BLE carries HID input only. */
    if (usb_driver && usb_driver->send_raw_hid) {
        usb_driver->send_raw_hid(data, length);
    }
}
#endif
