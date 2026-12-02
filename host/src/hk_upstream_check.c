/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * Assertions on the framework status macros in inc/hkos_types.h, not on a re-implementation of them.
 *
 * inc/hkos_types.h is where the framework packs a detailed status: base OSEK code
 * in the low half, variant in the high half, shift equal to the width of
 * StatusType. That packing is a macro, so it can be exercised directly on the host
 * as soon as the file parses - and it does parse (see docs/host-build-matrix.md).
 *
 * hk_status.c keeps the naming and decoding layer that the framework does not have
 * (hk_status_base_name). Its packing now comes from the same macro asserted here,
 * so there is one source of truth rather than two implementations that happen to
 * agree.
 */

#include <string.h>

#include "hk_check.h"

/* Same portability workaround as the list unit: hkos_types.h typedefs register_t,
 * which collides with the platform's register_t on Darwin/BSD. Scoped to this
 * translation unit; the register_t typedef in inc/hkos_types.h is untouched. */
#define register_t hkos_register_t
#include "hkos_types.h"
#undef register_t

#include "hk_status.h"

int hk_upstream_selftest(void)
{
	static const hk_status_t osek_bases[] = {
		E_OK, E_OS_ACCESS, E_OS_CALLEVEL, E_OS_ID, E_OS_LIMIT,
		E_OS_NOFUNC, E_OS_RESOURCE, E_OS_STATE, E_OS_VALUE,
	};
	const os_status_t shift = OS_STATUS_SHIFT;
	const os_status_t mask = (os_status_t)((1UL << shift) - 1UL);

	hk_check_reset();

	/* The host port and the framework must agree about the width of the variant
	 * field. If StatusType ever widens, this breaks the build instead of letting
	 * two encodings drift apart quietly. */
	HK_CHECK(shift == HK_STATUS_SHIFT);

	/* Variant 0 must reproduce the base code: this is what makes a truncation of
	 * the packed status back to StatusType lossless, which is exactly how the
	 * framework hands a detailed status to an API that only takes StatusType. */
	for (size_t i = 0; i < (sizeof(osek_bases) / sizeof(osek_bases[0])); i++) {
		HK_CHECK(OS_STATUS_TYPE_CONVERSION(osek_bases[i], 0U) == osek_bases[i]);
	}

	/* Base and variant round-trip through the macro. */
	for (size_t i = 0; i < (sizeof(osek_bases) / sizeof(osek_bases[0])); i++) {
		for (os_status_t variant = 0U; variant < 8U; variant++) {
			os_status_t status = OS_STATUS_TYPE_CONVERSION(osek_bases[i], variant);

			HK_CHECK((status & mask) == osek_bases[i]);
			HK_CHECK((os_status_t)(status >> shift) == variant);
			HK_CHECK((StatusType)status == (StatusType)osek_bases[i]);
		}
	}

	/* No collisions across the whole documented space. */
	for (size_t i = 0; i < (sizeof(osek_bases) / sizeof(osek_bases[0])); i++) {
		for (size_t j = 0; j < (sizeof(osek_bases) / sizeof(osek_bases[0])); j++) {
			for (os_status_t vi = 0U; vi < 8U; vi++) {
				for (os_status_t vj = 0U; vj < 8U; vj++) {
					os_status_t a = OS_STATUS_TYPE_CONVERSION(osek_bases[i], vi);
					os_status_t b = OS_STATUS_TYPE_CONVERSION(osek_bases[j], vj);

					HK_CHECK((a == b) == ((i == j) && (vi == vj)));
				}
			}
		}
	}

	/* The framework's named detailed codes are the macro applied to a base code;
	 * spot-check a few so a redefinition of the family shows up here. */
	HK_CHECK(OS_STATUS_OK == E_OK);
	HK_CHECK(OS_STATUS_ACCESS == E_OS_ACCESS);
	HK_CHECK(OS_STATUS_ID == E_OS_ID);
	HK_CHECK(OS_STATUS_ID_1 == OS_STATUS_TYPE_CONVERSION(E_OS_ID, 1U));
	HK_CHECK(OS_STATUS_ACCESS_RIGHT == OS_STATUS_TYPE_CONVERSION(E_OS_ACCESS, 1U));

	/* The host unit's private OSEK constants must be the same numbers the
	 * framework's generated header uses, otherwise a decode in the host tooling
	 * would name a different code than the framework reports. */
	HK_CHECK(HK_E_OK == E_OK);
	HK_CHECK(HK_E_OS_ACCESS == E_OS_ACCESS);
	HK_CHECK(HK_E_OS_CALLEVEL == E_OS_CALLEVEL);
	HK_CHECK(HK_E_OS_ID == E_OS_ID);
	HK_CHECK(HK_E_OS_LIMIT == E_OS_LIMIT);
	HK_CHECK(HK_E_OS_NOFUNC == E_OS_NOFUNC);
	HK_CHECK(HK_E_OS_RESOURCE == E_OS_RESOURCE);
	HK_CHECK(HK_E_OS_STATE == E_OS_STATE);
	HK_CHECK(HK_E_OS_VALUE == E_OS_VALUE);

	/* And the decoder must agree with the macro on a packed value. */
	HK_CHECK(hk_status_make(HK_E_OS_LIMIT, 5U) == OS_STATUS_TYPE_CONVERSION(E_OS_LIMIT, 5U));
	HK_CHECK(hk_status_base(hk_status_make(HK_E_OS_STATE, 3U)) == hk_status_base(OS_STATUS_TYPE_CONVERSION(E_OS_STATE, 3U)));
	HK_CHECK(strcmp(hk_status_base_name(hk_status_make(HK_E_OS_STATE, 3U)), "E_OS_STATE") == 0);

	return hk_check_failures();
}
