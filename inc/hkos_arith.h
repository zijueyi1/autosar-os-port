/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * Pure C11 arithmetic and boundary helpers shared between kernel modules under
 * src/ and host regression checks under host/. Intentionally free of NuttX
 * and generated configuration headers so both targets evaluate identical logic.
 */

#ifndef HKOS_ARITH_H
#define HKOS_ARITH_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

typedef const void *(*hkos_next_fn_t)(const void *node);

static inline uint32_t hkos_counter_reduce_elapsed(uint64_t elapsed, uint32_t max_allowed_value)
{
	uint64_t period = (uint64_t)max_allowed_value + 1ULL;

	return (uint32_t)(elapsed % period);
}

static inline uint32_t hkos_counter_add_u32(uint32_t curr, uint32_t add, uint32_t max_allowed_value)
{
	uint64_t period = (uint64_t)max_allowed_value + 1ULL;

	return (uint32_t)(((uint64_t)curr + (uint64_t)add) % period);
}

static inline uint32_t hkos_schedtable_calc_correction(uint32_t deviation_u32,
						       uint32_t max_lengthen_u32,
						       uint32_t max_shorten_u32)
{
	/* deviation and max_shorten are stored in uint32_t fields as two's-complement
	 * signed deltas (max_lengthen >= 0, max_shorten <= 0).
	 */
	int32_t dev = (int32_t)deviation_u32;
	int32_t max_len = (int32_t)max_lengthen_u32;
	int32_t max_sh = (int32_t)max_shorten_u32;
	int32_t correction;

	if (dev == 0) {
		correction = 0;
	} else if (dev > 0) {
		correction = (dev > max_len) ? max_len : dev;
	} else {
		correction = (dev < max_sh) ? max_sh : dev;
	}

	return (uint32_t)correction;
}

static inline int hkos_schedtable_rel_offset_valid(uint32_t offset,
						   uint32_t initial_offset,
						   uint32_t max_offset)
{
	if ((offset == 0U) || (initial_offset > max_offset) || (offset > (max_offset - initial_offset))) {
		return 0;
	}

	return 1;
}

static inline uint32_t hkos_schedtable_sync_phase(uint32_t sync_time_now, uint32_t duration)
{
	if (duration == 0U) {
		return 0U;
	}

	return sync_time_now % duration;
}

static inline uint32_t hkos_schedtable_sync_wait(uint32_t sync_time_now, uint32_t duration)
{
	uint32_t phase;

	if (duration == 0U) {
		return 0U;
	}

	phase = sync_time_now % duration;
	return (phase == 0U) ? 0U : (duration - phase);
}

static inline uint32_t hkos_schedtable_app_mask_clear(uint32_t mask, uint32_t app_id)
{
	if (app_id >= 32U) {
		return mask;
	}

	return mask & ~(1U << app_id);
}

static inline uint8_t hkos_u8_saturating_inc(uint8_t value)
{
	return (value < (uint8_t)UINT8_MAX) ? (uint8_t)(value + 1U) : (uint8_t)UINT8_MAX;
}

static inline int hkos_mempool_validate_block(uintptr_t block_addr,
						uintptr_t pool_start,
						uint32_t block_count,
						uint32_t payload_size,
						uint32_t mem_alignment,
						uint32_t block_hdr_size,
						uint32_t data_offset)
{
	uintptr_t align_mask;
	uintptr_t aligned_start;
	uint64_t align_mask64;
	uint64_t pool_data_offset;
	uint64_t stride;
	uintptr_t rel;

	if ((mem_alignment == 0U) || ((mem_alignment & (mem_alignment - 1U)) != 0U) ||
	    (block_count == 0U) || (block_hdr_size == 0U)) {
		return 0;
	}

	align_mask = (uintptr_t)(mem_alignment - 1U);
	if (pool_start > (UINTPTR_MAX - align_mask)) {
		return 0;
	}

	aligned_start = (pool_start + align_mask) & (~align_mask);
	align_mask64 = (uint64_t)(mem_alignment - 1U);
	pool_data_offset = ((uint64_t)block_hdr_size + align_mask64) & (~align_mask64);
	stride = ((uint64_t)payload_size + pool_data_offset + align_mask64) & (~align_mask64);

	if ((stride == 0ULL) || ((uint64_t)(uintptr_t)stride != stride)) {
		return 0;
	}

	if ((data_offset < block_hdr_size) || ((uint64_t)data_offset > pool_data_offset)) {
		return 0;
	}

	if (block_addr < aligned_start) {
		return 0;
	}

	rel = block_addr - aligned_start;
	if (((rel % (uintptr_t)stride) != 0U) || ((rel / (uintptr_t)stride) >= (uintptr_t)block_count)) {
		return 0;
	}

	return 1;
}

static inline int hkos_mempool_is_double_free(const void *head,
					      const void *target,
					      uint32_t available,
					      uint32_t block_count,
					      hkos_next_fn_t get_next)
{
	const void *cursor = head;

	if ((target == NULL) || (available >= block_count) || (get_next == NULL)) {
		return 1;
	}

	for (uint32_t steps = 0U; (cursor != NULL) && (steps < block_count); steps++) {
		if (cursor == target) {
			return 1;
		}
		cursor = get_next(cursor);
	}

	return 0;
}

#ifdef __cplusplus
}
#endif

#endif /* HKOS_ARITH_H */
