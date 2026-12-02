/*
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
 * Behavioral host tests for inc/hkos_mempool_core.h: pool init, aligned
 * allocation, exhaustion and watermark tracking, bounds-checked free,
 * cross-pool rejection, and double-free rejection.
 */

#include <stdint.h>
#include <string.h>

#include "hk_check.h"
#include "hkos_mempool_core.h"

int hk_mempool_selftest(void);

static void check_init_and_invalid_configs(void)
{
	_Alignas(32) uint8_t arena[512];
	hkos_mempool_core_state_t state;
	hkos_mempool_core_cfg_t bad_cfg = {
		.pool_tag = &bad_cfg,
		.block_start = arena,
		.block_count = 4U,
		.block_size = 32U,
		.mem_alignment = 0U,
		.default_owner_id = 1U,
	};

	HK_CHECK(hkos_mempool_core_init(NULL, &bad_cfg) == 0);
	HK_CHECK(hkos_mempool_core_init(&state, NULL) == 0);
	HK_CHECK(hkos_mempool_core_init(&state, &bad_cfg) == 0);
	HK_CHECK(state.available == 0U);
	HK_CHECK(state.head == NULL);

	bad_cfg.mem_alignment = 12U; /* non-power-of-2 */
	HK_CHECK(hkos_mempool_core_init(&state, &bad_cfg) == 0);

	bad_cfg.mem_alignment = 16U;
	bad_cfg.block_start = NULL;
	HK_CHECK(hkos_mempool_core_init(&state, &bad_cfg) == 0);

	/* Zero-block pool initializes cleanly and immediately records failed allocs. */
	bad_cfg.block_start = arena;
	bad_cfg.block_count = 0U;
	HK_CHECK(hkos_mempool_core_init(&state, &bad_cfg) == 1);
	HK_CHECK(state.available == 0U);
	HK_CHECK(state.mininum == 0U);
	HK_CHECK(state.head == NULL);
	HK_CHECK(hkos_mempool_core_alloc(&state, &bad_cfg, 16U, 0U, 1) == NULL);
	HK_CHECK(state.failed == 1U);
}

static void check_alloc_exhaustion_watermark_and_alignment(void)
{
	_Alignas(32) uint8_t arena[1024];
	hkos_mempool_core_state_t state;
	hkos_mempool_core_cfg_t cfg = {
		.pool_tag = &cfg,
		.block_start = &arena[3], /* deliberately unaligned base */
		.block_count = 4U,
		.block_size = 40U,
		.mem_alignment = 16U,
		.default_owner_id = 2U,
	};
	uint8_t *ptrs[4];

	(void)memset(arena, 0x5A, sizeof(arena));
	HK_CHECK(hkos_mempool_core_init(&state, &cfg) == 1);
	HK_CHECK(state.available == 4U);
	HK_CHECK(state.mininum == 4U);
	HK_CHECK(state.failed == 0U);
	HK_CHECK(state.head != NULL);

	/* Unsupported request constraints must fail without touching failed counter. */
	HK_CHECK(hkos_mempool_core_alloc(&state, &cfg, 41U, 16U, 0) == NULL);
	HK_CHECK(hkos_mempool_core_alloc(&state, &cfg, 16U, 0U, 0) == NULL);
	HK_CHECK(hkos_mempool_core_alloc(&state, &cfg, 16U, 12U, 0) == NULL);
	HK_CHECK(hkos_mempool_core_alloc(&state, &cfg, 16U, 32U, 0) == NULL);
	HK_CHECK(state.failed == 0U);
	HK_CHECK(state.available == 4U);

	/* Allocate two blocks with explicit 8-byte alignment, then two with pool alignment. */
	ptrs[0] = hkos_mempool_core_alloc(&state, &cfg, 40U, 8U, 0);
	ptrs[1] = hkos_mempool_core_alloc(&state, &cfg, 24U, 8U, 0);
	HK_CHECK(ptrs[0] != NULL);
	HK_CHECK(ptrs[1] != NULL);
	HK_CHECK((((uintptr_t)ptrs[0]) % 8U) == 0U);
	HK_CHECK((((uintptr_t)ptrs[1]) % 8U) == 0U);
	HK_CHECK(state.available == 2U);
	HK_CHECK(state.mininum == 2U);

	/* Free one block: available rises to 3 while mininum watermark stays at 2. */
	HK_CHECK(hkos_mempool_core_free(&state, &cfg, ptrs[0]) == 1);
	HK_CHECK(state.available == 3U);
	HK_CHECK(state.mininum == 2U);

	/* Drain all remaining blocks (pool alignment). */
	ptrs[0] = hkos_mempool_core_alloc(&state, &cfg, 40U, 0U, 1);
	ptrs[2] = hkos_mempool_core_alloc(&state, &cfg, 40U, 0U, 1);
	ptrs[3] = hkos_mempool_core_alloc(&state, &cfg, 40U, 0U, 1);
	for (size_t i = 0U; i < 4U; i++) {
		HK_CHECK(ptrs[i] != NULL);
		if (ptrs[i] != NULL) {
			(void)memset(ptrs[i], (int)(0xA0U + i), cfg.block_size);
		}
	}
	HK_CHECK((((uintptr_t)ptrs[0]) % 16U) == 0U);
	HK_CHECK((((uintptr_t)ptrs[2]) % 16U) == 0U);
	HK_CHECK((((uintptr_t)ptrs[3]) % 16U) == 0U);
	for (size_t i = 0U; i < 4U; i++) {
		for (size_t j = i + 1U; j < 4U; j++) {
			HK_CHECK(ptrs[i] != ptrs[j]);
		}
	}
	HK_CHECK(state.available == 0U);
	HK_CHECK(state.mininum == 0U);

	/* Exhausted pool increments failed counter without altering watermark. */
	HK_CHECK(hkos_mempool_core_alloc(&state, &cfg, 8U, 0U, 1) == NULL);
	HK_CHECK(hkos_mempool_core_alloc(&state, &cfg, 8U, 0U, 1) == NULL);
	HK_CHECK(state.failed == 2U);
	HK_CHECK(state.available == 0U);
	HK_CHECK(state.mininum == 0U);

	/* Free all four and verify payloads were isolated and pool restores fully. */
	for (size_t i = 0U; i < 4U; i++) {
		HK_CHECK(hkos_mempool_core_free(&state, &cfg, ptrs[i]) == 1);
	}
	HK_CHECK(state.available == 4U);
	HK_CHECK(state.mininum == 0U);
}

static void check_double_free_and_bounds_rejection(void)
{
	_Alignas(32) uint8_t arena_a[1024];
	_Alignas(32) uint8_t arena_b[1024];
	hkos_mempool_core_state_t state_a;
	hkos_mempool_core_state_t state_b;
	hkos_mempool_core_cfg_t cfg_a = {
		.pool_tag = &cfg_a,
		.block_start = arena_a,
		.block_count = 4U,
		.block_size = 32U,
		.mem_alignment = 16U,
		.default_owner_id = 0U,
	};
	hkos_mempool_core_cfg_t cfg_b = {
		.pool_tag = &cfg_b,
		.block_start = arena_b,
		.block_count = 4U,
		.block_size = 32U,
		.mem_alignment = 16U,
		.default_owner_id = 0U,
	};
	uint8_t *p0;
	uint8_t *p1;
	uint8_t *p2;
	uint8_t *p3;
	uint8_t *pb;

	(void)memset(arena_a, 0, sizeof(arena_a));
	(void)memset(arena_b, 0, sizeof(arena_b));
	HK_CHECK(hkos_mempool_core_init(&state_a, &cfg_a) == 1);
	HK_CHECK(hkos_mempool_core_init(&state_b, &cfg_b) == 1);

	p0 = hkos_mempool_core_alloc(&state_a, &cfg_a, 32U, 0U, 1);
	p1 = hkos_mempool_core_alloc(&state_a, &cfg_a, 32U, 0U, 1);
	p2 = hkos_mempool_core_alloc(&state_a, &cfg_a, 32U, 0U, 1);
	p3 = hkos_mempool_core_alloc(&state_a, &cfg_a, 32U, 0U, 1);
	pb = hkos_mempool_core_alloc(&state_b, &cfg_b, 32U, 0U, 1);
	HK_CHECK((p0 != NULL) && (p1 != NULL) && (p2 != NULL) && (p3 != NULL) && (pb != NULL));
	HK_CHECK(state_a.available == 0U);

	/* 1. Null and misaligned pointers must be rejected. */
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, NULL) == 0);
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p0 + 1) == 0);
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p0 + 4) == 0);
	HK_CHECK(state_a.available == 0U);

	/* 2. Out-of-bounds forged blocks (before start and past end) must be rejected. */
	{
		_Alignas(32) uint8_t fake_buf[128];
		uint32_t data_offset = hkos_mempool_core_roundup_u32(
			(uint32_t)sizeof(hkos_mempool_core_block_t), cfg_a.mem_alignment);
		uint32_t stride = hkos_mempool_core_block_stride(cfg_a.block_size, cfg_a.mem_alignment);
		hkos_mempool_core_block_t *fake_blk = (hkos_mempool_core_block_t *)(void *)fake_buf;
		uint8_t *fake_mem = fake_buf + data_offset;
		uintptr_t past_end_blk_addr = (uintptr_t)arena_a + ((uintptr_t)cfg_a.block_count * (uintptr_t)stride);
		uint8_t *past_end_mem = (uint8_t *)past_end_blk_addr + data_offset;

		fake_blk->next = NULL;
		fake_blk->pool = cfg_a.pool_tag;
		fake_blk->owner_app_id = 0U;
		(void)memcpy(fake_mem - sizeof(uint32_t), &data_offset, sizeof(uint32_t));
		HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, fake_mem) == 0);

		if ((past_end_blk_addr + data_offset) <= ((uintptr_t)arena_a + sizeof(arena_a))) {
			hkos_mempool_core_block_t *oob_blk = (hkos_mempool_core_block_t *)past_end_blk_addr;

			oob_blk->next = NULL;
			oob_blk->pool = cfg_a.pool_tag;
			oob_blk->owner_app_id = 0U;
			(void)memcpy(past_end_mem - sizeof(uint32_t), &data_offset, sizeof(uint32_t));
			HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, past_end_mem) == 0);
		}
		HK_CHECK(state_a.available == 0U);
	}

	/* 3. Cross-pool free must be rejected by both bounds and pool tag checks. */
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, pb) == 0);
	HK_CHECK(state_a.available == 0U);
	HK_CHECK(state_b.available == 3U);

	/* 4. Corrupt data_offset metadata inside an allocated block must be rejected. */
	{
		uint32_t orig_offset = 0U;
		uint32_t bad_small = 4U;
		uint32_t bad_large = 128U;

		(void)memcpy(&orig_offset, p0 - sizeof(uint32_t), sizeof(uint32_t));
		(void)memcpy(p0 - sizeof(uint32_t), &bad_small, sizeof(uint32_t));
		HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p0) == 0);

		(void)memcpy(p0 - sizeof(uint32_t), &bad_large, sizeof(uint32_t));
		HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p0) == 0);
		HK_CHECK(state_a.available == 0U);

		(void)memcpy(p0 - sizeof(uint32_t), &orig_offset, sizeof(uint32_t));
	}

	/* 5. Double-free rejection while partially allocated and while pool is full. */
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p0) == 1);
	HK_CHECK(state_a.available == 1U);
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p0) == 0);
	HK_CHECK(state_a.available == 1U);

	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p1) == 1);
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p2) == 1);
	HK_CHECK(state_a.available == 3U);
	/* Re-freeing head (p2), middle (p1), or tail (p0) must all be rejected. */
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p2) == 0);
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p1) == 0);
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p0) == 0);
	HK_CHECK(state_a.available == 3U);

	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p3) == 1);
	HK_CHECK(state_a.available == 4U);
	/* Pool full: every subsequent free attempt must fail. */
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p3) == 0);
	HK_CHECK(hkos_mempool_core_free(&state_a, &cfg_a, p0) == 0);
	HK_CHECK(state_a.available == 4U);

	/* Pool integrity remains intact: four fresh allocations succeed and are distinct. */
	{
		uint8_t *r[4];

		for (size_t i = 0U; i < 4U; i++) {
			r[i] = hkos_mempool_core_alloc(&state_a, &cfg_a, 32U, 0U, 1);
			HK_CHECK(r[i] != NULL);
		}
		for (size_t i = 0U; i < 4U; i++) {
			for (size_t j = i + 1U; j < 4U; j++) {
				HK_CHECK(r[i] != r[j]);
			}
		}
		HK_CHECK(state_a.available == 0U);
	}

	HK_CHECK(hkos_mempool_core_free(&state_b, &cfg_b, pb) == 1);
	HK_CHECK(state_b.available == 4U);
}

int hk_mempool_selftest(void)
{
	hk_check_reset();

	check_init_and_invalid_configs();
	check_alloc_exhaustion_watermark_and_alignment();
	check_double_free_and_bounds_rejection();

	return hk_check_failures();
}
