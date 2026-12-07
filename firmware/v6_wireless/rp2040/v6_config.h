// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

/* RP2040 I2C1 is physically routed to J2 as GP18 SDA / GP19 SCL. */
#define I2C_DRIVER I2CD1
#define I2C1_SDA_PIN GP18
#define I2C1_SCL_PIN GP19
#define I2C1_CLOCK_SPEED 100000

