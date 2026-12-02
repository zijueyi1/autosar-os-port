/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * Checks for the atomic port. Two kinds:
 *   - single-threaded semantics: return-previous-value, mask arithmetic, CAS
 *     success and failure;
 *   - a concurrent check with four threads, because the property that matters
 *     (no lost update) is invisible in single-threaded tests. The threads set
 *     their own CPU bit in a shared mask and increment a CAS-counter; at the end
 *     all four bits must be set and the counter must equal the total iteration
 *     count. A non-atomic implementation loses updates here on any SMP host.
 *
 * This is a host property test, not a proof: it says the operations behave
 * atomically on this host under contention, which is exactly the level of
 * evidence available without a target.
 */

#include <pthread.h>
#include <stdint.h>

#include "hk_atomic.h"
#include "hk_check.h"

#define HK_THREADS 4
#define HK_ITERATIONS 20000

struct hk_atomic_arena {
	hk_atomic_t cpu_mask;
	hk_atomic_t counter;
};

struct hk_worker_arg {
	struct hk_atomic_arena *arena;
	unsigned bit;
};

static void *bit_worker(void *arg)
{
	struct hk_worker_arg *w = (struct hk_worker_arg *)arg;

	for (int i = 0; i < HK_ITERATIONS; i++) {
		HK_CPUSET_SET(w->arena->cpu_mask, w->bit);

		/* CAS loop: the same shape a spinlock or a reference count uses. */
		uint32_t expected;
		uint32_t desired;

		do {
			expected = hk_atomic_load(&w->arena->counter);
			desired = expected + 1U;
		} while (!hk_atomic_cas(&w->arena->counter, expected, desired));
	}

	return NULL;
}

int hk_atomic_selftest(void)
{
	hk_atomic_t atom;
	struct hk_atomic_arena arena;
	struct hk_worker_arg args[HK_THREADS];
	pthread_t threads[HK_THREADS];
	uint32_t previous;

	hk_check_reset();

	/* Single-threaded contract. */
	hk_atomic_init(&atom, 0U);
	HK_CHECK(hk_atomic_load(&atom) == 0U);

	previous = hk_atomic_or(&atom, 0x1U);
	HK_CHECK(previous == 0U);
	HK_CHECK(hk_atomic_load(&atom) == 0x1U);

	previous = hk_atomic_or(&atom, 0x4U);
	HK_CHECK(previous == 0x1U);
	HK_CHECK(hk_atomic_load(&atom) == 0x5U);

	previous = hk_atomic_and(&atom, ~0x1U);
	HK_CHECK(previous == 0x5U);
	HK_CHECK(hk_atomic_load(&atom) == 0x4U);

	HK_CHECK(hk_atomic_cas(&atom, 0x4U, 0x40U));
	HK_CHECK(hk_atomic_load(&atom) == 0x40U);
	HK_CHECK(!hk_atomic_cas(&atom, 0x4U, 0x80U));
	HK_CHECK(hk_atomic_load(&atom) == 0x40U);

	HK_CHECK(hk_atomic_fetch_add(&atom, 0x1U) == 0x40U);
	HK_CHECK(hk_atomic_load(&atom) == 0x41U);

	/* CPU-mask helpers. */
	hk_atomic_init(&atom, 0U);
	HK_CPUSET_SET(atom, 0U);
	HK_CPUSET_SET(atom, 3U);
	HK_CHECK(HK_CPUSET_ISSET(atom, 0U));
	HK_CHECK(!HK_CPUSET_ISSET(atom, 1U));
	HK_CHECK(HK_CPUSET_ISSET(atom, 3U));
	HK_CPUSET_CLR(atom, 0U);
	HK_CHECK(!HK_CPUSET_ISSET(atom, 0U));
	HK_CPUSET_ZERO(atom);
	HK_CHECK(HK_CPUSET_ISZERO(atom));

	/* Contended property check. */
	hk_atomic_init(&arena.cpu_mask, 0U);
	hk_atomic_init(&arena.counter, 0U);

	for (unsigned i = 0; i < HK_THREADS; i++) {
		args[i].arena = &arena;
		args[i].bit = i;
		HK_CHECK(pthread_create(&threads[i], NULL, bit_worker, &args[i]) == 0);
	}
	for (unsigned i = 0; i < HK_THREADS; i++) {
		(void)pthread_join(threads[i], NULL);
	}

	HK_CHECK(hk_atomic_load(&arena.counter) == (uint32_t)(HK_THREADS * HK_ITERATIONS));
	for (unsigned i = 0; i < HK_THREADS; i++) {
		HK_CHECK(HK_CPUSET_ISSET(arena.cpu_mask, i));
	}
	HK_CHECK(!HK_CPUSET_ISSET(arena.cpu_mask, HK_THREADS));

	return hk_check_failures();
}
