// SPDX-License-Identifier: GPL-2.0-or-later
#include "agentpad_wireless.h"

#include <string.h>

bool ap_charge_allowed(const ap_main_inputs_t *inputs) {
    return inputs && inputs->usb == AP_USB_CONFIGURED_500MA &&
           inputs->main_oled_budget_ma <= AP_MAIN_OLED_CHARGE_BUDGET_MA;
}

ap_transport_t ap_select_transport(const ap_main_inputs_t *inputs) {
    if (!inputs) {
        return AP_TRANSPORT_NONE;
    }
    if (inputs->nrf_ready) {
        return AP_TRANSPORT_BLE;
    }
    return inputs->usb == AP_USB_CONFIGURED_500MA ? AP_TRANSPORT_USB
                                                  : AP_TRANSPORT_NONE;
}

ap_main_step_t ap_main_step(ap_main_state_t *state, const ap_main_inputs_t *inputs) {
    ap_main_step_t step = {
        .outputs = {
            .chg_en = ap_charge_allowed(inputs),
            .transport = ap_select_transport(inputs),
        },
        .release_transport = AP_TRANSPORT_NONE,
    };

    if (!state) {
        return step;
    }
    if (state->active_transport != step.outputs.transport) {
        step.release_transport = state->active_transport;
        state->active_transport = step.outputs.transport;
    }
    return step;
}

ap_battery_band_t ap_battery_band(uint16_t vddh_mv, bool usb5_down_active) {
    if (usb5_down_active) {
        return AP_BATTERY_UNKNOWN;
    }
    if (vddh_mv < 3300u) {
        return AP_BATTERY_CRITICAL;
    }
    if (vddh_mv < 3600u) {
        return AP_BATTERY_LOW;
    }
    if (vddh_mv < 3900u) {
        return AP_BATTERY_MEDIUM;
    }
    return AP_BATTERY_HIGH;
}

bool ap_aux_power_step(ap_aux_power_state_t *state, uint16_t vddh_mv,
                       bool firmware_ready, bool charge_source_confirmed) {
    if (!state) {
        return false;
    }
    if (vddh_mv < AP_AUX_CUTOFF_MV) {
        state->enabled = false;
        state->cutoff_latched = true;
    } else if (!firmware_ready) {
        state->enabled = false;
    } else if (state->cutoff_latched) {
        if (charge_source_confirmed && vddh_mv >= AP_AUX_RECOVERY_MV) {
            state->cutoff_latched = false;
            state->enabled = true;
        }
    } else if (!state->enabled && vddh_mv >= AP_AUX_RECOVERY_MV) {
        state->enabled = true;
    }
    return state->enabled;
}

bool ap_status_ready(const ap_status_t *status) {
    return status && (status->flags & AP_STATUS_READY) != 0u;
}

uint8_t ap_report_expected_length(ap_report_kind_t kind) {
    static const uint8_t lengths[] = {
        0,
        AP_REPORT_KEYBOARD_BYTES,
        AP_REPORT_NKRO_BYTES,
        AP_REPORT_CONSUMER_BYTES,
        AP_REPORT_SYSTEM_BYTES,
        AP_REPORT_MOUSE_BYTES,
        AP_REPORT_JOYSTICK_BYTES,
    };
    return kind >= AP_REPORT_KEYBOARD && kind <= AP_REPORT_JOYSTICK
               ? lengths[kind]
               : 0u;
}

bool ap_report_valid(const ap_report_t *report) {
    return report && report->length != 0u &&
           report->length == ap_report_expected_length(report->kind);
}

bool ap_report_from_qmk(ap_report_kind_t kind, const void *qmk_report,
                        uint8_t qmk_length, bool has_report_id,
                        ap_report_t *out) {
    uint8_t payload_length = ap_report_expected_length(kind);
    uint8_t prefix = has_report_id ? 1u : 0u;
    if (!qmk_report || !out || payload_length == 0u ||
        qmk_length != (uint8_t)(payload_length + prefix)) {
        return false;
    }
    out->kind = kind;
    out->length = payload_length;
    memcpy(out->data, (const uint8_t *)qmk_report + prefix, payload_length);
    return true;
}
