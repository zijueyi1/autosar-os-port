/*
 * Copyright (c) 2025 Li Auto Inc. and its affiliates
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * Portable implementation of the framework's packed status codes. This is the
 * error-domain half of the framework's error source made usable without the OS: the same
 * encoding, the same "variant outside the OSEK code space" decision, none of the
 * per-context last-error bookkeeping (which needs the generated context tables).
 */

#include "hk_status.h"

/* The packing itself is the framework's macro, so there is one implementation of
 * it in the tree. This unit keeps only the decoding and naming layer that the
 * framework does not have. */
/* See host/src/hk_list_check.c for why register_t is renamed in host units. */
#define register_t hkos_register_t
#include "hkos_types.h"
#undef register_t

_Static_assert((sizeof(StatusType) * 8U) == HK_STATUS_SHIFT,
	       "StatusType width disagrees with the host port's HK_STATUS_SHIFT");

hk_status_t hk_status_make(hk_status_t base, uint32_t variant)
{
	return (hk_status_t)OS_STATUS_TYPE_CONVERSION(base, variant);
}

hk_status_t hk_status_base(hk_status_t status)
{
	return status & (hk_status_t)((1UL << OS_STATUS_SHIFT) - 1UL);
}

uint32_t hk_status_variant(hk_status_t status)
{
	return (uint32_t)(status >> OS_STATUS_SHIFT);
}

bool hk_status_is_base(hk_status_t status)
{
	return hk_status_variant(status) == 0U;
}

const char *hk_status_base_name(hk_status_t status)
{
	static const char *const names[] = {
		"E_OK",      "E_OS_ACCESS", "E_OS_CALLEVEL", "E_OS_ID",     "E_OS_LIMIT",
		"E_OS_NOFUNC", "E_OS_RESOURCE", "E_OS_STATE", "E_OS_VALUE",
	};

	hk_status_t base = hk_status_base(status);

	if (base < (hk_status_t)(sizeof(names) / sizeof(names[0]))) {
		return names[base];
	}
	return "vendor-extension";
}
