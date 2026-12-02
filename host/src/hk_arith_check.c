/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * Host regression checks for inc/hkos_arith.h, the shared C11 arithmetic and
 * boundary helpers used by counter, schedule-table, mempool, and IOC modules.
 */

#include <stdint.h>

#include "hk_check.h"
#include "hkos_arith.h"

int hk_arith_selftest(void);

struct hk_mempool_test_node {
	struct hk_mempool_test_node *next;
	uint32_t tag;
};

static const void *hk_test_node_next(const void *node)
{
	return ((const struct hk_mempool_test_node *)node)->next;
}

static void check_counter_wrap(void)
{
	/* Free-running 32-bit counter (max_allowed_value = 0xFFFFFFFFU): period is 2^32,
	 * which must not wrap to 0 in 32-bit arithmetic.
	 */
	HK_CHECK(hkos_counter_reduce_elapsed(0ULL, UINT32_MAX) == 0U);
	HK_CHECK(hkos_counter_reduce_elapsed(1ULL, UINT32_MAX) == 1U);
	HK_CHECK(hkos_counter_reduce_elapsed((uint64_t)UINT32_MAX, UINT32_MAX) == UINT32_MAX);
	HK_CHECK(hkos_counter_reduce_elapsed(0x100000000ULL, UINT32_MAX) == 0U);
	HK_CHECK(hkos_counter_reduce_elapsed(0x10000002AULL, UINT32_MAX) == 42U);
	HK_CHECK(hkos_counter_reduce_elapsed(0x123456789ABCDEF0ULL, UINT32_MAX) == 0x9ABCDEF0U);

	/* Bounded counter (0..999, period = 1000). */
	HK_CHECK(hkos_counter_reduce_elapsed(0ULL, 999U) == 0U);
	HK_CHECK(hkos_counter_reduce_elapsed(999ULL, 999U) == 999U);
	HK_CHECK(hkos_counter_reduce_elapsed(1000ULL, 999U) == 0U);
	HK_CHECK(hkos_counter_reduce_elapsed(2507ULL, 999U) == 507U);

	/* Single-tick counter (max_allowed_value = 0, period = 1). */
	HK_CHECK(hkos_counter_reduce_elapsed(12345ULL, 0U) == 0U);

	/* Counter addition with wraparound at max_allowed_value. */
	HK_CHECK(hkos_counter_add_u32(0xFFFFFFF0U, 0x20U, UINT32_MAX) == 0x10U);
	HK_CHECK(hkos_counter_add_u32(UINT32_MAX, 1U, UINT32_MAX) == 0U);
	HK_CHECK(hkos_counter_add_u32(0x80000000U, 0x80000000U, 0x80000000U) == 0x7FFFFFFFU);
	HK_CHECK(hkos_counter_add_u32(990U, 15U, 999U) == 5U);
}

static void check_schedtable_deviation(void)
{
	const uint32_t max_len = 10U;
	const uint32_t max_sh = (uint32_t)(-5); /* Generator negates OsScheduleTableMaxShorten. */

	/* Zero deviation must yield zero correction rather than max_shorten. */
	HK_CHECK(hkos_schedtable_calc_correction(0U, max_len, max_sh) == 0U);

	/* Positive deviation: clamped above max_lengthen, exact below. */
	HK_CHECK(hkos_schedtable_calc_correction(25U, max_len, max_sh) == 10U);
	HK_CHECK(hkos_schedtable_calc_correction(10U, max_len, max_sh) == 10U);
	HK_CHECK(hkos_schedtable_calc_correction(7U, max_len, max_sh) == 7U);

	/* Negative deviation (two's complement): clamped below max_shorten, exact above. */
	HK_CHECK((int32_t)hkos_schedtable_calc_correction((uint32_t)(-25), max_len, max_sh) == -5);
	HK_CHECK((int32_t)hkos_schedtable_calc_correction((uint32_t)(-5), max_len, max_sh) == -5);
	HK_CHECK((int32_t)hkos_schedtable_calc_correction((uint32_t)(-3), max_len, max_sh) == -3);

	/* Zero limits clamp without inverting direction. */
	HK_CHECK(hkos_schedtable_calc_correction((uint32_t)(-12), max_len, 0U) == 0U);
	HK_CHECK(hkos_schedtable_calc_correction(12U, 0U, max_sh) == 0U);

	/* Multi-step convergence from -17 to 0 with max_shorten = -5. */
	int32_t dev = -17;
	int steps = 0;

	while ((dev != 0) && (steps < 10)) {
		uint32_t corr = hkos_schedtable_calc_correction((uint32_t)dev, max_len, max_sh);

		dev -= (int32_t)corr;
		steps++;
	}
	HK_CHECK(dev == 0);
	HK_CHECK(steps == 4);
}

static void check_schedtable_rel_offset_and_sync(void)
{
	/* Unsigned overflow guard on offset + initial_offset <= max_offset. */
	HK_CHECK(hkos_schedtable_rel_offset_valid(0xFFFFFFF8U, 10U, 1000U) == 0);
	HK_CHECK(hkos_schedtable_rel_offset_valid(0U, 10U, 1000U) == 0);
	HK_CHECK(hkos_schedtable_rel_offset_valid(990U, 10U, 1000U) == 1);
	HK_CHECK(hkos_schedtable_rel_offset_valid(991U, 10U, 1000U) == 0);
	HK_CHECK(hkos_schedtable_rel_offset_valid(UINT32_MAX, 0U, UINT32_MAX) == 1);
	HK_CHECK(hkos_schedtable_rel_offset_valid(1U, UINT32_MAX, UINT32_MAX) == 0);
	HK_CHECK(hkos_schedtable_rel_offset_valid(5U, 1001U, 1000U) == 0);

	/* Phase normalization when sync_time_now > duration. */
	HK_CHECK(hkos_schedtable_sync_phase(1500U, 1000U) == 500U);
	HK_CHECK(hkos_schedtable_sync_wait(1500U, 1000U) == 500U);

	HK_CHECK(hkos_schedtable_sync_phase(1000U, 1000U) == 0U);
	HK_CHECK(hkos_schedtable_sync_wait(1000U, 1000U) == 0U);

	HK_CHECK(hkos_schedtable_sync_phase(0U, 1000U) == 0U);
	HK_CHECK(hkos_schedtable_sync_wait(0U, 1000U) == 0U);

	HK_CHECK(hkos_schedtable_sync_phase(250U, 1000U) == 250U);
	HK_CHECK(hkos_schedtable_sync_wait(250U, 1000U) == 750U);

	HK_CHECK(hkos_schedtable_sync_phase(UINT32_MAX, 1000U) == (UINT32_MAX % 1000U));
	HK_CHECK(hkos_schedtable_sync_wait(UINT32_MAX, 1000U) == (1000U - (UINT32_MAX % 1000U)));

	HK_CHECK(hkos_schedtable_sync_phase(123U, 0U) == 0U);
	HK_CHECK(hkos_schedtable_sync_wait(123U, 0U) == 0U);

	for (uint32_t t = 0U; t < 3500U; t += 137U) {
		HK_CHECK(hkos_schedtable_sync_phase(t, 1000U) < 1000U);
		HK_CHECK(hkos_schedtable_sync_wait(t, 1000U) < 1000U);
	}
}

static void check_mempool_bounds_and_double_free(void)
{
	_Alignas(16) uint8_t arena[512];
	const uint32_t align = 16U;
	const uint32_t hdr_size = 24U;
	const uint32_t payload = 32U;
	const uint32_t count = 4U;
	const uint32_t pool_data_offset = 32U; /* 24 rounded up to 16 */
	const uint32_t stride = 64U;           /* (32 + 32) rounded up to 16 */
	const uintptr_t base = (uintptr_t)&arena[0];
	const uintptr_t unaligned_start = (uintptr_t)&arena[3];
	const uintptr_t aligned_from_3 = (unaligned_start + 15U) & (~(uintptr_t)15U);

	/* Valid block starts across all slots. */
	for (uint32_t k = 0U; k < count; k++) {
		uintptr_t blk = base + (uintptr_t)(k * stride);

		HK_CHECK(hkos_mempool_validate_block(blk, base, count, payload, align, hdr_size, hdr_size) == 1);
		HK_CHECK(hkos_mempool_validate_block(blk, base, count, payload, align, hdr_size, pool_data_offset) == 1);
	}

	/* Unaligned pool_start rounds up to aligned_from_3. */
	HK_CHECK(hkos_mempool_validate_block(aligned_from_3, unaligned_start, count, payload, align, hdr_size, pool_data_offset) == 1);
	HK_CHECK(hkos_mempool_validate_block(unaligned_start, unaligned_start, count, payload, align, hdr_size, pool_data_offset) == 0);

	/* Out-of-bounds and misaligned block pointers must be rejected. */
	HK_CHECK(hkos_mempool_validate_block(base - stride, base, count, payload, align, hdr_size, pool_data_offset) == 0);
	HK_CHECK(hkos_mempool_validate_block(base + (uintptr_t)(count * stride), base, count, payload, align, hdr_size, pool_data_offset) == 0);
	HK_CHECK(hkos_mempool_validate_block(base + 8U, base, count, payload, align, hdr_size, pool_data_offset) == 0);

	/* Corrupt data_offset or invalid pool configuration must be rejected. */
	HK_CHECK(hkos_mempool_validate_block(base, base, count, payload, align, hdr_size, hdr_size - 4U) == 0);
	HK_CHECK(hkos_mempool_validate_block(base, base, count, payload, align, hdr_size, pool_data_offset + 16U) == 0);
	HK_CHECK(hkos_mempool_validate_block(base, base, count, payload, 0U, hdr_size, pool_data_offset) == 0);
	HK_CHECK(hkos_mempool_validate_block(base, base, count, payload, 12U, hdr_size, pool_data_offset) == 0);
	HK_CHECK(hkos_mempool_validate_block(base, base, 0U, payload, align, hdr_size, pool_data_offset) == 0);

	/* Double-free detection over freelist nodes. */
	struct hk_mempool_test_node nodes[4];

	for (uint32_t i = 0U; i < 4U; i++) {
		nodes[i].tag = i;
		nodes[i].next = (i > 0U) ? &nodes[i - 1U] : NULL;
	}

	/* Pool already full (available == block_count): reject any free. */
	HK_CHECK(hkos_mempool_is_double_free(&nodes[3], &nodes[0], 4U, 4U, hk_test_node_next) == 1);

	/* Simulate allocating nodes[3] and nodes[2], leaving head = &nodes[1]. */
	struct hk_mempool_test_node *head = &nodes[1];

	HK_CHECK(hkos_mempool_is_double_free(head, &nodes[3], 2U, 4U, hk_test_node_next) == 0);
	HK_CHECK(hkos_mempool_is_double_free(head, &nodes[2], 2U, 4U, hk_test_node_next) == 0);
	HK_CHECK(hkos_mempool_is_double_free(head, &nodes[1], 2U, 4U, hk_test_node_next) == 1);
	HK_CHECK(hkos_mempool_is_double_free(head, &nodes[0], 2U, 4U, hk_test_node_next) == 1);
	HK_CHECK(hkos_mempool_is_double_free(NULL, &nodes[0], 0U, 4U, hk_test_node_next) == 0);
	HK_CHECK(hkos_mempool_is_double_free(head, NULL, 2U, 4U, hk_test_node_next) == 1);

	/* Corrupted cycle must terminate within block_count iterations. */
	nodes[0].next = &nodes[1];
	nodes[1].next = &nodes[0];
	HK_CHECK(hkos_mempool_is_double_free(&nodes[0], &nodes[2], 2U, 4U, hk_test_node_next) == 0);
	HK_CHECK(hkos_mempool_is_double_free(&nodes[0], &nodes[1], 2U, 4U, hk_test_node_next) == 1);
}

static void check_mask_and_saturating_drop_cnt(void)
{
	uint32_t mask = 0x0000000FU;

	mask = hkos_schedtable_app_mask_clear(mask, 2U);
	HK_CHECK(mask == 0x0000000BU);
	mask = hkos_schedtable_app_mask_clear(mask, 2U);
	HK_CHECK(mask == 0x0000000BU);
	mask = hkos_schedtable_app_mask_clear(mask, 32U);
	HK_CHECK(mask == 0x0000000BU);

	uint8_t drop_cnt = 0U;

	for (int i = 0; i < 300; i++) {
		drop_cnt = hkos_u8_saturating_inc(drop_cnt);
	}
	HK_CHECK(drop_cnt == UINT8_MAX);
	HK_CHECK(hkos_u8_saturating_inc(UINT8_MAX) == UINT8_MAX);
}

int hk_arith_selftest(void)
{
	hk_check_reset();

	check_counter_wrap();
	check_schedtable_deviation();
	check_schedtable_rel_offset_and_sync();
	check_mempool_bounds_and_double_free();
	check_mask_and_saturating_drop_cnt();

	return hk_check_failures();
}
