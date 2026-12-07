// SPDX-License-Identifier: Apache-2.0
/* Conventional Zephyr HIDS service, adapted from samples/bluetooth/peripheral_hids. */
#include "hid_service.h"
#include "agentpad_hid_report_map.h"

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/sys/util.h>

#include <string.h>
#include <errno.h>

struct hids_info { uint16_t version; uint8_t country; uint8_t flags; } __packed;
struct hids_report_ref { uint8_t id; uint8_t type; } __packed;

static struct hids_info info = {.version = 0x0111, .country = 0, .flags = BIT(1)};
static struct hids_report_ref refs[] = {
    {1, 1}, {2, 1}, {3, 1}, {4, 1}, {5, 1}, {6, 1},
};
static uint8_t ctrl_point;
static bool connected;

/* Keyboard, NKRO, consumer, system-control, mouse, and two-axis joystick. */
static const uint8_t report_map[] = {AP_HID_REPORT_MAP_BYTES};

static ssize_t read_info(struct bt_conn *c, const struct bt_gatt_attr *a, void *b,
                         uint16_t l, uint16_t o) {
    return bt_gatt_attr_read(c, a, b, l, o, &info, sizeof(info));
}
static ssize_t read_map(struct bt_conn *c, const struct bt_gatt_attr *a, void *b,
                        uint16_t l, uint16_t o) {
    return bt_gatt_attr_read(c, a, b, l, o, report_map, sizeof(report_map));
}
static ssize_t read_ref(struct bt_conn *c, const struct bt_gatt_attr *a, void *b,
                        uint16_t l, uint16_t o) {
    return bt_gatt_attr_read(c, a, b, l, o, a->user_data, sizeof(struct hids_report_ref));
}
static ssize_t read_empty(struct bt_conn *c, const struct bt_gatt_attr *a, void *b,
                          uint16_t l, uint16_t o) {
    return bt_gatt_attr_read(c, a, b, l, o, NULL, 0);
}
static ssize_t write_ctrl(struct bt_conn *c, const struct bt_gatt_attr *a,
                          const void *b, uint16_t l, uint16_t o, uint8_t f) {
    ARG_UNUSED(c); ARG_UNUSED(a); ARG_UNUSED(f);
    if (o != 0 || l != 1) return BT_GATT_ERR(BT_ATT_ERR_INVALID_OFFSET);
    ctrl_point = *(const uint8_t *)b;
    return l;
}
static void ccc(const struct bt_gatt_attr *a, uint16_t value) { ARG_UNUSED(a); ARG_UNUSED(value); }

#define INPUT_REPORT(n) \
    BT_GATT_CHARACTERISTIC(BT_UUID_HIDS_REPORT, BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY, \
        BT_GATT_PERM_READ_ENCRYPT, read_empty, NULL, NULL), \
    BT_GATT_CCC(ccc, BT_GATT_PERM_READ_ENCRYPT | BT_GATT_PERM_WRITE_ENCRYPT), \
    BT_GATT_DESCRIPTOR(BT_UUID_HIDS_REPORT_REF, BT_GATT_PERM_READ_ENCRYPT, read_ref, NULL, &refs[n])

BT_GATT_SERVICE_DEFINE(hog,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_HIDS),
    BT_GATT_CHARACTERISTIC(BT_UUID_HIDS_INFO, BT_GATT_CHRC_READ, BT_GATT_PERM_READ,
                           read_info, NULL, &info),
    BT_GATT_CHARACTERISTIC(BT_UUID_HIDS_REPORT_MAP, BT_GATT_CHRC_READ, BT_GATT_PERM_READ,
                           read_map, NULL, NULL),
    INPUT_REPORT(0), INPUT_REPORT(1), INPUT_REPORT(2), INPUT_REPORT(3),
    INPUT_REPORT(4), INPUT_REPORT(5),
    BT_GATT_CHARACTERISTIC(BT_UUID_HIDS_CTRL_POINT, BT_GATT_CHRC_WRITE_WITHOUT_RESP,
                           BT_GATT_PERM_WRITE_ENCRYPT, NULL, write_ctrl, &ctrl_point));

static const uint8_t value_attr_index[] = {0, 6, 10, 14, 18, 22, 26};
BUILD_ASSERT(ARRAY_SIZE(attr_hog) == 31, "HIDS attribute layout changed");

static void on_connected(struct bt_conn *conn, uint8_t err) {
    if (!err) { connected = true; (void)bt_conn_set_security(conn, BT_SECURITY_L2); }
}
static void on_disconnected(struct bt_conn *conn, uint8_t reason) {
    ARG_UNUSED(conn); ARG_UNUSED(reason); connected = false;
}
BT_CONN_CB_DEFINE(ap_conn_callbacks) = {
    .connected = on_connected,
    .disconnected = on_disconnected,
};

int ap_hid_service_init(void) {
    for (uint8_t kind = AP_REPORT_KEYBOARD; kind <= AP_REPORT_JOYSTICK; ++kind) {
        const uint8_t value = value_attr_index[kind];
        const struct hids_report_ref *ref = hog.attrs[value + 2u].user_data;
        if (bt_uuid_cmp(hog.attrs[value].uuid, BT_UUID_HIDS_REPORT) ||
            bt_uuid_cmp(hog.attrs[value + 2u].uuid, BT_UUID_HIDS_REPORT_REF) ||
            !ref || ref->id != kind || ref->type != 1u) {
            return -EINVAL;
        }
    }
    return 0;
}
bool ap_hid_connected(void) { return connected; }

int ap_hid_send(const ap_report_t *report) {
    if (!ap_report_valid(report)) {
        return -EINVAL;
    }
    return bt_gatt_notify(NULL, &hog.attrs[value_attr_index[report->kind]],
                          report->data, report->length);
}
