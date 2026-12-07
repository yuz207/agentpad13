// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "agentpad_wireless.h"

int ap_hid_service_init(void);
int ap_hid_send(const ap_report_t *report);
bool ap_hid_connected(void);

