// SPDX-License-Identifier: GPL-2.0-or-later
/* Host emulation of the actual RP2040/QMK adapter with only QMK APIs mocked. */
#include "agentpad_wireless.h"
#include "qmk_stub_common.h"

#include <stdio.h>
#include <string.h>

#define NKRO_ENABLE
#define JOYSTICK_ENABLE
#define RAW_ENABLE
#include "../rp2040/agentpad_v6_qmk.c"

static unsigned checks;
#define CHECK(expr) do {                                                        \
    ++checks;                                                                  \
    if (!(expr)) {                                                             \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);       \
        return 1;                                                              \
    }                                                                          \
} while (0)

typedef struct {
    ap_report_kind_t kind;
    uint8_t length;
    uint8_t data[AP_REPORT_DATA_MAX];
} report_log_t;

typedef struct {
    uint8_t address_7bit;
    uint8_t reg;
    uint8_t length;
} bus_log_t;

#define SSD1306_ADDRESS_3C 0x3cu
#define SSD1306_ADDRESS_3D 0x3du
#define QMK_WIRE_ADDRESS(address_7bit) ((uint8_t)((address_7bit) << 1u))

static bool mock_chg_en;
static bool mock_nrf_ready;
static bool mock_i2c_online = true;
static bool mock_oled_present;
static uint16_t mock_now;
static unsigned mock_i2c_init_count;
static unsigned mock_raw_count;
static unsigned mock_usb_counts[AP_REPORT_JOYSTICK + 1];
static unsigned mock_ble_count;
static unsigned mock_context_count;
static uint8_t mock_last_context;
static report_log_t mock_ble[64];
static bus_log_t mock_bus[128];
static unsigned mock_bus_count;
static host_driver_t *mock_active_driver;

static uint8_t mock_leds(void) { return 0x5au; }
static void mock_usb_keyboard(report_keyboard_t *report) {
    (void)report; ++mock_usb_counts[AP_REPORT_KEYBOARD];
}
static void mock_usb_nkro(report_nkro_t *report) {
    (void)report; ++mock_usb_counts[AP_REPORT_NKRO];
}
static void mock_usb_mouse(report_mouse_t *report) {
    (void)report; ++mock_usb_counts[AP_REPORT_MOUSE];
}
static void mock_usb_extra(report_extra_t *report) {
    ++mock_usb_counts[report->report_id == REPORT_ID_CONSUMER
                          ? AP_REPORT_CONSUMER : AP_REPORT_SYSTEM];
}
static void mock_usb_raw(uint8_t *data, uint8_t length) {
    (void)data; (void)length; ++mock_raw_count;
}
static host_driver_t mock_usb_driver = {
    .keyboard_leds = mock_leds,
    .send_keyboard = mock_usb_keyboard,
    .send_nkro = mock_usb_nkro,
    .send_mouse = mock_usb_mouse,
    .send_extra = mock_usb_extra,
    .send_raw_hid = mock_usb_raw,
};

void gpio_set_pin_output(pin_t pin) { (void)pin; }
void gpio_write_pin(pin_t pin, bool value) {
    if (pin == GP24) mock_chg_en = value;
}
void gpio_write_pin_low(pin_t pin) { gpio_write_pin(pin, false); }
void i2c_init(void) { ++mock_i2c_init_count; }
int i2c_write_register(uint8_t address, uint8_t reg, const uint8_t *data,
                       uint16_t length, uint16_t timeout) {
    (void)timeout;
    uint8_t address_7bit = (uint8_t)(address >> 1u);
    if (address_7bit == SSD1306_ADDRESS_3C || address_7bit == SSD1306_ADDRESS_3D) {
        if (!mock_oled_present) return I2C_STATUS_ERROR;
        if (mock_bus_count < sizeof(mock_bus) / sizeof(mock_bus[0]))
            mock_bus[mock_bus_count++] = (bus_log_t){address_7bit, reg, (uint8_t)length};
        return I2C_STATUS_SUCCESS;
    }
    if (address != AP_NRF_QMK_I2C_ADDRESS || !mock_i2c_online) return I2C_STATUS_ERROR;
    if (mock_bus_count < sizeof(mock_bus) / sizeof(mock_bus[0]))
        mock_bus[mock_bus_count++] = (bus_log_t){AP_NRF_I2C_ADDRESS_7BIT, reg, (uint8_t)length};
    if (reg == AP_REG_CONTEXT && length == 1u) {
        ++mock_context_count;
        mock_last_context = data[0];
    } else if (reg == AP_REG_REPORT && length >= 2u &&
               length == (uint16_t)(data[1] + 2u) &&
               mock_ble_count < sizeof(mock_ble) / sizeof(mock_ble[0])) {
        report_log_t *entry = &mock_ble[mock_ble_count++];
        entry->kind = (ap_report_kind_t)data[0];
        entry->length = data[1];
        memcpy(entry->data, data + 2, data[1]);
    }
    return I2C_STATUS_SUCCESS;
}
int i2c_read_register(uint8_t address, uint8_t reg, uint8_t *data,
                      uint16_t length, uint16_t timeout) {
    (void)timeout;
    if (!mock_i2c_online || address != AP_NRF_QMK_I2C_ADDRESS ||
        reg != AP_REG_STATUS || length != 2u) return I2C_STATUS_ERROR;
    if (mock_bus_count < sizeof(mock_bus) / sizeof(mock_bus[0]))
        mock_bus[mock_bus_count++] = (bus_log_t){AP_NRF_I2C_ADDRESS_7BIT, reg, (uint8_t)length};
    data[0] = mock_nrf_ready ? AP_STATUS_READY : 0u;
    data[1] = AP_BATTERY_HIGH;
    return I2C_STATUS_SUCCESS;
}
uint16_t timer_elapsed(uint16_t last) { return (uint16_t)(mock_now - last); }
uint16_t timer_read(void) { return mock_now; }
host_driver_t *host_get_driver(void) { return &mock_usb_driver; }
void host_set_driver(host_driver_t *driver) { mock_active_driver = driver; }
void send_joystick(report_joystick_t *report) {
    (void)report; ++mock_usb_counts[AP_REPORT_JOYSTICK];
}

static unsigned usb_total(void) {
    unsigned total = 0;
    for (unsigned kind = AP_REPORT_KEYBOARD; kind <= AP_REPORT_JOYSTICK; ++kind)
        total += mock_usb_counts[kind];
    return total;
}

static const report_log_t *ble_report(ap_report_kind_t kind, unsigned occurrence) {
    for (unsigned i = 0; i < mock_ble_count; ++i) {
        if (mock_ble[i].kind == kind && occurrence-- == 0u) return &mock_ble[i];
    }
    return NULL;
}

static void poll(void) {
    mock_now = (uint16_t)(mock_now + AP_STATUS_POLL_MS);
    matrix_scan_user();
}

static int oled_write(uint8_t address_7bit, uint8_t control,
                      const uint8_t *payload, uint8_t length) {
    return i2c_write_register(QMK_WIRE_ADDRESS(address_7bit), control, payload,
                              length, AP_I2C_TIMEOUT_MS);
}

static unsigned bus_count(uint8_t address_7bit, uint8_t reg) {
    unsigned count = 0;
    for (unsigned i = 0; i < mock_bus_count; ++i)
        if (mock_bus[i].address_7bit == address_7bit && mock_bus[i].reg == reg) ++count;
    return count;
}

int main(void) {
    keyboard_pre_init_user();
    CHECK(!mock_chg_en);
    keyboard_post_init_user();
    CHECK(mock_i2c_init_count == 1u);
    CHECK(wireless_state.active_transport == AP_TRANSPORT_NONE);

    /* Standalone USB boots and authorizes dead-pack charging without the nRF. */
    notify_usb_device_state_change_user((struct usb_device_state){USB_DEVICE_STATE_CONFIGURED});
    CHECK(mock_chg_en);
    poll();
    CHECK(mock_active_driver == &bridge_driver);
    CHECK(wireless_state.active_transport == AP_TRANSPORT_USB);
    CHECK(mock_last_context == AP_CONTEXT_USB5_DOWN_ACTIVE);

    report_keyboard_t keyboard = {.mods = 1u, .keys = {4u, 5u}};
    report_nkro_t nkro = {.report_id = REPORT_ID_NKRO, .mods = 2u, .bits = {0x80u}};
    report_mouse_t mouse = {.report_id = REPORT_ID_MOUSE, .buttons = 1u, .x = 2, .y = -3, .v = 4, .h = -5};
    report_extra_t consumer = {.report_id = REPORT_ID_CONSUMER, .usage = 0x123u};
    report_extra_t system = {.report_id = REPORT_ID_SYSTEM, .usage = 0x81u};
    report_joystick_t joystick = {.report_id = REPORT_ID_JOYSTICK, .axes = {-511, 511}};
    mock_active_driver->send_keyboard(&keyboard);
    mock_active_driver->send_nkro(&nkro);
    mock_active_driver->send_mouse(&mouse);
    mock_active_driver->send_extra(&consumer);
    mock_active_driver->send_extra(&system);
    agentpad_v6_send_joystick(&joystick);
    if (usb_total() != 12u) fprintf(stderr, "usb total after live reports: %u\n", usb_total());
    CHECK(usb_total() == 12u); /* Six zero-state replay reports plus six live reports. */

    /* A ready attached nRF wins, releases every USB report, and replays all state. */
    mock_nrf_ready = true;
    poll();
    CHECK(wireless_state.active_transport == AP_TRANSPORT_BLE);
    CHECK(mock_chg_en);
    CHECK(usb_total() == 18u);
    CHECK(mock_ble_count == 6u);
    for (unsigned kind = AP_REPORT_KEYBOARD; kind <= AP_REPORT_JOYSTICK; ++kind) {
        const report_log_t *entry = ble_report((ap_report_kind_t)kind, 0u);
        CHECK(entry != NULL);
        CHECK(entry->length == ap_report_expected_length((ap_report_kind_t)kind));
    }
    CHECK(ble_report(AP_REPORT_KEYBOARD, 0u)->data[0] == keyboard.mods);
    CHECK(ble_report(AP_REPORT_NKRO, 0u)->data[0] == nkro.mods);
    CHECK(ble_report(AP_REPORT_CONSUMER, 0u)->data[0] == 0x23u);
    CHECK(ble_report(AP_REPORT_MOUSE, 0u)->data[2] == (uint8_t)-3);
    CHECK(ble_report(AP_REPORT_JOYSTICK, 0u)->data[0] == (uint8_t)(-511 & 0xff));

    /* BLE carries later input; raw management HID deliberately stays on USB. */
    keyboard.mods = 3u;
    mock_active_driver->send_keyboard(&keyboard);
    CHECK(mock_ble_count == 7u && mock_ble[6].kind == AP_REPORT_KEYBOARD);
    uint8_t raw[2] = {0x55u, 0xaau};
    mock_active_driver->send_raw_hid(raw, sizeof(raw));
    CHECK(mock_raw_count == 1u);

    /* Detach/not-ready releases BLE and immediately restores configured USB. */
    mock_i2c_online = false;
    poll();
    CHECK(wireless_state.active_transport == AP_TRANSPORT_USB);
    CHECK(usb_total() == 24u);

    /* Suspend disables charge immediately and then releases the USB transport. */
    notify_usb_device_state_change_user((struct usb_device_state){USB_DEVICE_STATE_SUSPEND});
    CHECK(!mock_chg_en);
    poll();
    CHECK(wireless_state.active_transport == AP_TRANSPORT_NONE);
    CHECK(usb_total() == 30u);

    /* One RP I2C controller safely addresses optional SSD1306 and nRF targets. */
    const uint8_t oled_command[] = {0xaeu};
    const uint8_t oled_pixels[] = {0x11u, 0x22u, 0x33u};
    uint8_t status_wire[2] = {0};
    mock_i2c_online = false;
    mock_oled_present = false;
    wireless_state = (ap_main_state_t){0};
    usb_state = AP_USB_OFF;
    service_wireless();
    CHECK(wireless_state.active_transport == AP_TRANSPORT_NONE);
    CHECK(oled_write(SSD1306_ADDRESS_3C, 0x00u, oled_command, sizeof(oled_command)) == I2C_STATUS_ERROR);
    CHECK(i2c_read_register(AP_NRF_QMK_I2C_ADDRESS, AP_REG_STATUS, status_wire,
                            sizeof(status_wire), AP_I2C_TIMEOUT_MS) == I2C_STATUS_ERROR);

    mock_oled_present = true;
    wireless_state = (ap_main_state_t){0};
    usb_state = AP_USB_CONFIGURED_500MA;
    service_wireless();
    CHECK(wireless_state.active_transport == AP_TRANSPORT_USB);
    CHECK(oled_write(SSD1306_ADDRESS_3C, 0x00u, oled_command, sizeof(oled_command)) == I2C_STATUS_SUCCESS);
    CHECK(oled_write(SSD1306_ADDRESS_3D, 0x40u, oled_pixels, sizeof(oled_pixels)) == I2C_STATUS_SUCCESS);
    CHECK(i2c_read_register(AP_NRF_QMK_I2C_ADDRESS, AP_REG_STATUS, status_wire,
                            sizeof(status_wire), AP_I2C_TIMEOUT_MS) == I2C_STATUS_ERROR);

    mock_oled_present = false;
    mock_i2c_online = true;
    mock_nrf_ready = true;
    wireless_state = (ap_main_state_t){0};
    usb_state = AP_USB_OFF;
    service_wireless();
    CHECK(wireless_state.active_transport == AP_TRANSPORT_BLE);
    CHECK(oled_write(SSD1306_ADDRESS_3C, 0x40u, oled_pixels, sizeof(oled_pixels)) == I2C_STATUS_ERROR);
    CHECK(i2c_read_register(AP_NRF_QMK_I2C_ADDRESS, AP_REG_STATUS, status_wire,
                            sizeof(status_wire), AP_I2C_TIMEOUT_MS) == I2C_STATUS_SUCCESS);
    CHECK(i2c_write_register(AP_NRF_QMK_I2C_ADDRESS, AP_REG_CONTEXT,
                             (const uint8_t[]){AP_CONTEXT_USB5_DOWN_ACTIVE}, 1u,
                             AP_I2C_TIMEOUT_MS) == I2C_STATUS_SUCCESS);

    mock_oled_present = true;
    mock_nrf_ready = true;
    wireless_state = (ap_main_state_t){0};
    usb_state = AP_USB_CONFIGURED_500MA;
    mock_bus_count = 0;
    CHECK(oled_write(SSD1306_ADDRESS_3C, 0x00u, oled_command, sizeof(oled_command)) == I2C_STATUS_SUCCESS);
    service_wireless();
    CHECK(oled_write(SSD1306_ADDRESS_3C, 0x40u, oled_pixels, sizeof(oled_pixels)) == I2C_STATUS_SUCCESS);
    CHECK(oled_write(SSD1306_ADDRESS_3D, 0x40u, oled_pixels, sizeof(oled_pixels)) == I2C_STATUS_SUCCESS);
    bridge_keyboard(&keyboard);
    CHECK(bus_count(SSD1306_ADDRESS_3C, 0x00u) == 1u);
    CHECK(bus_count(SSD1306_ADDRESS_3C, 0x40u) == 1u);
    CHECK(bus_count(SSD1306_ADDRESS_3D, 0x40u) == 1u);
    CHECK(bus_count(AP_NRF_I2C_ADDRESS_7BIT, AP_REG_STATUS) == 1u);
    CHECK(bus_count(AP_NRF_I2C_ADDRESS_7BIT, AP_REG_CONTEXT) == 1u);
    CHECK(bus_count(AP_NRF_I2C_ADDRESS_7BIT, AP_REG_REPORT) == 7u);
    CHECK(SSD1306_ADDRESS_3C != AP_NRF_I2C_ADDRESS_7BIT &&
          SSD1306_ADDRESS_3D != AP_NRF_I2C_ADDRESS_7BIT);
    for (unsigned i = 0; i < mock_bus_count; ++i) {
        CHECK(mock_bus[i].address_7bit == SSD1306_ADDRESS_3C ||
              mock_bus[i].address_7bit == SSD1306_ADDRESS_3D ||
              mock_bus[i].address_7bit == AP_NRF_I2C_ADDRESS_7BIT);
        if (mock_bus[i].address_7bit == SSD1306_ADDRESS_3C ||
            mock_bus[i].address_7bit == SSD1306_ADDRESS_3D)
            CHECK(mock_bus[i].reg == 0x00u || mock_bus[i].reg == 0x40u);
        else
            CHECK(mock_bus[i].reg == AP_REG_STATUS || mock_bus[i].reg == AP_REG_CONTEXT ||
                  mock_bus[i].reg == AP_REG_REPORT);
    }

    printf("PASS: %u actual-QMK-adapter emulation checks\n", checks);
    return 0;
}
