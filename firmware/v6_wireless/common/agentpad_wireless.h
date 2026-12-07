// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define AP_NRF_I2C_ADDRESS_7BIT 0x42u
/* Pinned QMK/ChibiOS expects the address argument in wire format and shifts it. */
#define AP_NRF_QMK_I2C_ADDRESS (AP_NRF_I2C_ADDRESS_7BIT << 1u)
#define AP_MAIN_OLED_CHARGE_BUDGET_MA 330u
#define AP_AUX_CUTOFF_MV 3300u
#define AP_AUX_RECOVERY_MV 3600u
#define AP_REPORT_DATA_MAX 32u
#define AP_REPORT_KEYBOARD_BYTES 8u
#define AP_REPORT_NKRO_BYTES 31u
#define AP_REPORT_CONSUMER_BYTES 2u
#define AP_REPORT_SYSTEM_BYTES 2u
#define AP_REPORT_MOUSE_BYTES 5u
#define AP_REPORT_JOYSTICK_BYTES 4u

#define AP_REG_STATUS 0x00u
#define AP_REG_CONTEXT 0x10u
#define AP_REG_REPORT 0x20u
#define AP_CONTEXT_USB5_DOWN_ACTIVE (1u << 0)

typedef enum {
    AP_USB_OFF = 0,
    AP_USB_CONFIGURED_500MA,
    AP_USB_SUSPENDED,
} ap_usb_state_t;

typedef enum {
    AP_TRANSPORT_NONE = 0,
    AP_TRANSPORT_USB,
    AP_TRANSPORT_BLE,
} ap_transport_t;

typedef enum {
    AP_BATTERY_UNKNOWN = 0,
    AP_BATTERY_CRITICAL,
    AP_BATTERY_LOW,
    AP_BATTERY_MEDIUM,
    AP_BATTERY_HIGH,
} ap_battery_band_t;

typedef enum {
    AP_REPORT_KEYBOARD = 1,
    AP_REPORT_NKRO,
    AP_REPORT_CONSUMER,
    AP_REPORT_SYSTEM,
    AP_REPORT_MOUSE,
    AP_REPORT_JOYSTICK,
} ap_report_kind_t;

enum {
    AP_STATUS_READY = 1u << 0,
    AP_STATUS_BLE_CONNECTED = 1u << 1,
    AP_STATUS_PWR_EN = 1u << 2,
    AP_STATUS_BATTERY_VALID = 1u << 3,
};

typedef struct {
    ap_usb_state_t usb;
    uint16_t main_oled_budget_ma;
    bool nrf_ready;
} ap_main_inputs_t;

typedef struct {
    bool chg_en;
    ap_transport_t transport;
} ap_main_outputs_t;

typedef struct {
    ap_transport_t active_transport;
} ap_main_state_t;

typedef struct {
    bool enabled;
    bool cutoff_latched;
} ap_aux_power_state_t;

typedef struct {
    ap_main_outputs_t outputs;
    ap_transport_t release_transport;
} ap_main_step_t;

typedef struct {
    uint8_t flags;
    ap_battery_band_t battery_band;
} ap_status_t;

typedef struct {
    ap_report_kind_t kind;
    uint8_t length;
    uint8_t data[AP_REPORT_DATA_MAX];
} ap_report_t;

bool ap_charge_allowed(const ap_main_inputs_t *inputs);
ap_transport_t ap_select_transport(const ap_main_inputs_t *inputs);
ap_main_step_t ap_main_step(ap_main_state_t *state, const ap_main_inputs_t *inputs);

/* VDDH is the cell/SYS rail.  While USB5_DOWN is active it is not cell voltage. */
ap_battery_band_t ap_battery_band(uint16_t vddh_mv, bool usb5_down_active);
bool ap_aux_power_step(ap_aux_power_state_t *state, uint16_t vddh_mv,
                       bool firmware_ready, bool charge_source_confirmed);

bool ap_status_ready(const ap_status_t *status);
uint8_t ap_report_expected_length(ap_report_kind_t kind);
bool ap_report_valid(const ap_report_t *report);
bool ap_report_from_qmk(ap_report_kind_t kind, const void *qmk_report,
                        uint8_t qmk_length, bool has_report_id,
                        ap_report_t *out);
