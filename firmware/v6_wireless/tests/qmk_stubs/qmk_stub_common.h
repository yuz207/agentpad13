#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t pin_t;

#define GP24 24u

#define REPORT_ID_NKRO 2u
#define REPORT_ID_CONSUMER 3u
#define REPORT_ID_SYSTEM 4u
#define REPORT_ID_MOUSE 5u
#define REPORT_ID_JOYSTICK 6u

typedef struct {
    uint8_t mods;
    uint8_t reserved;
    uint8_t keys[6];
} report_keyboard_t;

typedef struct {
    uint8_t report_id;
    uint8_t mods;
    uint8_t bits[30];
} report_nkro_t;

typedef struct {
    uint8_t report_id;
    uint16_t usage;
} __attribute__((packed)) report_extra_t;

typedef struct {
    uint8_t report_id;
    uint8_t buttons;
    int8_t x;
    int8_t y;
    int8_t v;
    int8_t h;
} report_mouse_t;

typedef struct {
    uint8_t report_id;
    int16_t axes[2];
} __attribute__((packed)) report_joystick_t;

typedef struct host_driver {
    uint8_t (*keyboard_leds)(void);
    void (*send_keyboard)(report_keyboard_t *report);
    void (*send_nkro)(report_nkro_t *report);
    void (*send_mouse)(report_mouse_t *report);
    void (*send_extra)(report_extra_t *report);
    void (*send_raw_hid)(uint8_t *data, uint8_t length);
} host_driver_t;

enum {
    I2C_STATUS_SUCCESS = 0,
    I2C_STATUS_ERROR = 1,
};

struct usb_device_state {
    uint8_t configure_state;
};

#define USB_DEVICE_STATE_CONFIGURED 1u
#define USB_DEVICE_STATE_SUSPEND 2u

void gpio_set_pin_output(pin_t pin);
void gpio_write_pin(pin_t pin, bool value);
void gpio_write_pin_low(pin_t pin);
void i2c_init(void);
int i2c_write_register(uint8_t address, uint8_t reg, const uint8_t *data,
                       uint16_t length, uint16_t timeout);
int i2c_read_register(uint8_t address, uint8_t reg, uint8_t *data,
                      uint16_t length, uint16_t timeout);
uint16_t timer_elapsed(uint16_t last);
uint16_t timer_read(void);
host_driver_t *host_get_driver(void);
void host_set_driver(host_driver_t *driver);
void send_joystick(report_joystick_t *report);
