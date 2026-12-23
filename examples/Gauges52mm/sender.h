/**
 * @file sender.h
 * @brief Two-point scale for 0-5 V automotive senders and gauge outputs, without hardware.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <math.h>

/** @brief Straight line between two points of the datasheet, with a range check. */
struct Sender {
	float volts_a, value_a, volts_b, value_b;	/**< Two points from the manual. */
	float lowest, highest;	/**< Outside these volts the wire is broken or shorted. */

	/** @brief Convert a voltage. @param volts Voltage at the sender, before the divider. @return Value, or NAN for a fault. */
	float value(float volts) const {
		if (!(volts >= lowest && volts <= highest) || volts_a == volts_b) { return NAN; }
		return value_a + (volts - volts_a) * (value_b - value_a) / (volts_b - volts_a);
	}
};
