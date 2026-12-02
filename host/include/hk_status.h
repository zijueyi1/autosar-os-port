/*
 * Copyright (c) 2025 Li Auto Inc. and its affiliates
 * Copyright 2026 Evan Yi
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * Decode and naming layer over the packed status word
 * (OS_STATUS_TYPE_CONVERSION and the OS_STATUS_* family in inc/hkos_types.h).
 * Changes:
 *   - renamed to hk_status_* and re-expressed as functions instead of macros so
 *     that the packing can be asserted instead of trusted;
 *   - the base codes are defined here with their OSEK/ISO 17356-3 values,
 *     because the framework takes them from the generated Os_Types.h;
 *   - the vendor extension codes (E_OS_PROTECTION_*, E_OS_IOC_*, ...) are NOT
 *     reproduced: they belong to the generator's type set, and inventing values
 *     for them would make this unit fiction. Unknown bases decode as
 *     "vendor extension".
 *
 * The encoding is unchanged: base code in the low half, variant in the high
 * half, with the shift equal to the width of StatusType (8 bits in AUTOSAR CP).
 */

#ifndef HK_STATUS_H
#define HK_STATUS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t hk_status_t;

/* Width of StatusType in AUTOSAR CP. The framework derives this from
 * sizeof(StatusType); here it is fixed and asserted instead. */
#define HK_STATUS_SHIFT 8U
#define HK_STATUS_BASE_MASK ((hk_status_t)((1UL << HK_STATUS_SHIFT) - 1UL))

/* OSEK / ISO 17356-3 base status codes. */
#define HK_E_OK ((hk_status_t)0U)
#define HK_E_OS_ACCESS ((hk_status_t)1U)
#define HK_E_OS_CALLEVEL ((hk_status_t)2U)
#define HK_E_OS_ID ((hk_status_t)3U)
#define HK_E_OS_LIMIT ((hk_status_t)4U)
#define HK_E_OS_NOFUNC ((hk_status_t)5U)
#define HK_E_OS_RESOURCE ((hk_status_t)6U)
#define HK_E_OS_STATE ((hk_status_t)7U)
#define HK_E_OS_VALUE ((hk_status_t)8U)

/* Pack a detail variant onto a base code. Variant 0 is the base code itself,
 * which is what makes a plain truncation to StatusType safe. */
hk_status_t hk_status_make(hk_status_t base, uint32_t variant);

hk_status_t hk_status_base(hk_status_t status);

uint32_t hk_status_variant(hk_status_t status);

bool hk_status_is_base(hk_status_t status);

/* Name of the base code, or "vendor-extension" for anything outside the OSEK
 * set. Never returns NULL. */
const char *hk_status_base_name(hk_status_t status);

#ifdef __cplusplus
}
#endif

#endif /* HK_STATUS_H */
