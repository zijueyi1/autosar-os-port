/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * Checks for hk_status and OS_STATUS_TYPE_CONVERSION:
 *   - variant 0 reproduces the base code exactly, making StatusType truncation
 *     lossless;
 *   - distinct (base, variant) pairs produce distinct packed values;
 *   - base codes wider than StatusType are masked so upper bits cannot bleed
 *     into or collide with variant bits.
 */

#include <string.h>

#include "hk_check.h"
#include "hk_status.h"

/* Scoped rename avoids colliding with Darwin/BSD register_t via <stdio.h>. */
#define register_t hkos_register_t
#include "hkos_types.h"
#undef register_t

int hk_status_selftest(void)
{
	static const hk_status_t osek_bases[] = {
		HK_E_OK,      HK_E_OS_ACCESS,   HK_E_OS_CALLEVEL, HK_E_OS_ID,     HK_E_OS_LIMIT,
		HK_E_OS_NOFUNC, HK_E_OS_RESOURCE, HK_E_OS_STATE,  HK_E_OS_VALUE,
	};

	hk_check_reset();

	/* Variant 0 is the base code itself. */
	for (size_t i = 0; i < (sizeof(osek_bases) / sizeof(osek_bases[0])); i++) {
		HK_CHECK(hk_status_make(osek_bases[i], 0U) == osek_bases[i]);
		HK_CHECK(hk_status_is_base(hk_status_make(osek_bases[i], 0U)));
	}

	/* Base and variant round-trip. */
	for (uint32_t variant = 0U; variant < 8U; variant++) {
		hk_status_t status = hk_status_make(HK_E_OS_ACCESS, variant);

		HK_CHECK(hk_status_base(status) == HK_E_OS_ACCESS);
		HK_CHECK(hk_status_variant(status) == variant);
		HK_CHECK(hk_status_is_base(status) == (variant == 0U));
	}

	/* The packed value truncates to the base code: this is exactly how the
	 * framework hands a detailed status to an AUTOSAR API that only takes
	 * StatusType. */
	HK_CHECK((uint8_t)hk_status_make(HK_E_OS_LIMIT, 7U) == (uint8_t)HK_E_OS_LIMIT);

	/* No collisions across the documented variant range. */
	for (size_t i = 0; i < (sizeof(osek_bases) / sizeof(osek_bases[0])); i++) {
		for (size_t j = 0; j < (sizeof(osek_bases) / sizeof(osek_bases[0])); j++) {
			for (uint32_t vi = 0U; vi < 8U; vi++) {
				for (uint32_t vj = 0U; vj < 8U; vj++) {
					hk_status_t a = hk_status_make(osek_bases[i], vi);
					hk_status_t b = hk_status_make(osek_bases[j], vj);

					HK_CHECK((a == b) == ((i == j) && (vi == vj)));
				}
			}
		}
	}

	/* Base masking: high bits above StatusType width must be masked off before
	 * packing the variant so an overflowing base never collides with variant bits. */
	{
		const hk_status_t overflow_access = (1U << HK_STATUS_SHIFT) | HK_E_OS_ACCESS;
		const hk_status_t overflow_id = (0x55U << HK_STATUS_SHIFT) | HK_E_OS_ID;
		const hk_status_t repacked = hk_status_make(HK_E_OS_VALUE, 5U);
		const os_status_t high_mask = 0xFFFFFF00U;

		HK_CHECK(hk_status_make(overflow_access, 2U) == hk_status_make(HK_E_OS_ACCESS, 2U));
		HK_CHECK(hk_status_base(hk_status_make(overflow_access, 2U)) == HK_E_OS_ACCESS);
		HK_CHECK(hk_status_variant(hk_status_make(overflow_access, 2U)) == 2U);

		HK_CHECK(hk_status_make(overflow_id, 0U) == HK_E_OS_ID);
		HK_CHECK(hk_status_variant(hk_status_make(overflow_id, 0U)) == 0U);
		HK_CHECK(hk_status_is_base(hk_status_make(overflow_id, 0U)));

		HK_CHECK(hk_status_make(repacked, 2U) == hk_status_make(HK_E_OS_VALUE, 2U));
		HK_CHECK(hk_status_variant(hk_status_make(repacked, 2U)) == 2U);

		HK_CHECK(OS_STATUS_TYPE_CONVERSION(overflow_access, 2U) == OS_STATUS_TYPE_CONVERSION(E_OS_ACCESS, 2U));
		HK_CHECK(OS_STATUS_TYPE_CONVERSION(overflow_id, 0U) == (os_status_t)E_OS_ID);
		HK_CHECK(OS_STATUS_TYPE_CONVERSION(OS_STATUS_TYPE_CONVERSION(E_OS_VALUE, 5U), 2U) ==
			 OS_STATUS_TYPE_CONVERSION(E_OS_VALUE, 2U));
		HK_CHECK(OS_STATUS_TYPE_CONVERSION(high_mask | (os_status_t)E_OS_LIMIT, 1U) ==
			 OS_STATUS_TYPE_CONVERSION(E_OS_LIMIT, 1U));
	}

	/* Names: the OSEK set resolves, anything above it is reported as a vendor
	 * extension instead of being guessed. */
	HK_CHECK(strcmp(hk_status_base_name(HK_E_OK), "E_OK") == 0);
	HK_CHECK(strcmp(hk_status_base_name(hk_status_make(HK_E_OS_STATE, 3U)), "E_OS_STATE") == 0);
	HK_CHECK(strcmp(hk_status_base_name(hk_status_make(HK_E_OS_VALUE + 40U, 0U)), "vendor-extension") == 0);
	HK_CHECK(hk_status_base_name(HK_E_OS_VALUE) != NULL);

	return hk_check_failures();
}
