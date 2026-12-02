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
 * The atomic contract this implements is the one the framework delegates to its
 * compiler header. C11 <stdatomic.h> replaces it; the memory-ordering
 * requirement is unchanged.
 *
 * The atomic wrapper header contains no code at all: it includes the vendor compiler
 * header and <nuttx/irq.h>, and the actual operations (Os_AtomicOr, Os_AtomicAnd,
 * the Atomic type) come from the vendor compiler header. Its contract is therefore
 * undocumented, and every consumer in the framework depends on that contract:
 *
 *   - Os_AtomicOr/Os_AtomicAnd are read-modify-write, so two cores updating the
 *     same word cannot lose an update;
 *   - CPUSET_SET/CPUSET_CLR use them on the enabled/started CPU masks, i.e. the
 *     masks are the synchronisation point of the SMP bring-up path.
 *
 * This header fixes the contract in one place and implements it twice: C11
 * <stdatomic.h> here, and (later, if a freestanding target needs it) a
 * compiler-intrinsic build behind the same interface. Nothing above this layer
 * may see which one is in use.
 */

#ifndef HK_ATOMIC_H
#define HK_ATOMIC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct hk_atomic_s {
	volatile uint32_t value;
} hk_atomic_t;

void hk_atomic_init(hk_atomic_t *atom, uint32_t value);

uint32_t hk_atomic_load(const hk_atomic_t *atom);

void hk_atomic_store(hk_atomic_t *atom, uint32_t value);

/* Read-modify-write. Both return the value observed before the update, which is
 * the same contract the vendor Os_AtomicOr/Os_AtomicAnd family provides. */
uint32_t hk_atomic_or(hk_atomic_t *atom, uint32_t mask);

uint32_t hk_atomic_and(hk_atomic_t *atom, uint32_t mask);

uint32_t hk_atomic_fetch_add(hk_atomic_t *atom, uint32_t increment);

bool hk_atomic_cas(hk_atomic_t *atom, uint32_t expect, uint32_t desired);

/* CPU-mask helpers, mirroring CPUSET_SET / CPUSET_CLR / CPUSET_ISSET. */
#define HK_CPUSET_SET(cpuset, n) ((void)hk_atomic_or(&(cpuset), (uint32_t)(1UL << (n))))
#define HK_CPUSET_CLR(cpuset, n) ((void)hk_atomic_and(&(cpuset), (uint32_t)(~(1UL << (n)))))
#define HK_CPUSET_ZERO(cpuset) ((void)hk_atomic_and(&(cpuset), 0U))
#define HK_CPUSET_ISSET(cpuset, n) ((hk_atomic_load(&(cpuset)) & (uint32_t)(1UL << (n))) != 0U)
#define HK_CPUSET_ISZERO(cpuset) (hk_atomic_load(&(cpuset)) == 0U)

#ifdef __cplusplus
}
#endif

#endif /* HK_ATOMIC_H */
