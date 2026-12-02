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
 * Pure C11 lock-free pool-block freelist helpers shared between
 * src/mem/hkos_mempool.c and host/src/hk_mempool_check.c. Intentionally free
 * of NuttX and generated configuration headers so both targets run identical
 * init, allocation, bounds-checked free, double-free rejection, and watermark
 * tracking logic.
 */

#ifndef HKOS_MEMPOOL_CORE_H
#define HKOS_MEMPOOL_CORE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "hkos_arith.h"

typedef struct hkos_mempool_core_block_s {
	struct hkos_mempool_core_block_s *next;
	const void *pool;
	uint32_t owner_app_id;
	uint32_t data_offset;
} hkos_mempool_core_block_t;

typedef struct hkos_mempool_core_state_s {
	hkos_mempool_core_block_t *head;
	uint32_t available;
	uint32_t mininum;
	uint32_t failed;
} hkos_mempool_core_state_t;

typedef struct hkos_mempool_core_cfg_s {
	const void *pool_tag;
	void *block_start;
	uint32_t block_count;
	uint32_t block_size;
	uint32_t mem_alignment;
	uint32_t default_owner_id;
} hkos_mempool_core_cfg_t;

static inline uint32_t hkos_mempool_core_roundup_u32(uint32_t value, uint32_t alignment)
{
	uint32_t mask = alignment - 1U;

	return (value + mask) & (~mask);
}

static inline uint32_t hkos_mempool_core_block_stride(uint32_t block_size, uint32_t mem_alignment)
{
	uint32_t data_offset;

	if ((mem_alignment == 0U) || ((mem_alignment & (mem_alignment - 1U)) != 0U)) {
		return 0U;
	}
	data_offset = hkos_mempool_core_roundup_u32((uint32_t)sizeof(hkos_mempool_core_block_t), mem_alignment);
	if ((data_offset < (uint32_t)sizeof(hkos_mempool_core_block_t)) ||
	    (block_size > (UINT32_MAX - data_offset - (mem_alignment - 1U)))) {
		return 0U;
	}
	return hkos_mempool_core_roundup_u32(block_size + data_offset, mem_alignment);
}

static inline const void *hkos_mempool_core_block_next(const void *node)
{
	return ((const hkos_mempool_core_block_t *)node)->next;
}

static inline int hkos_mempool_core_init(hkos_mempool_core_state_t *state,
					 const hkos_mempool_core_cfg_t *cfg)
{
	uintptr_t align_mask;
	uintptr_t block_start_addr;
	uint32_t stride;

	if (state == NULL) {
		return 0;
	}
	state->head = NULL;
	state->available = 0U;
	state->mininum = 0U;
	state->failed = 0U;

	if ((cfg == NULL) || (cfg->block_start == NULL)) {
		return 0;
	}

	stride = hkos_mempool_core_block_stride(cfg->block_size, cfg->mem_alignment);
	if (stride == 0U) {
		return 0;
	}

	align_mask = (uintptr_t)(cfg->mem_alignment - 1U);
	if ((uintptr_t)cfg->block_start > (UINTPTR_MAX - align_mask)) {
		return 0;
	}
	block_start_addr = ((uintptr_t)cfg->block_start + align_mask) & (~align_mask);

	state->available = cfg->block_count;
	state->mininum = cfg->block_count;
	state->failed = 0U;
	for (uint32_t index = 0U; index < cfg->block_count; index++) {
		uintptr_t block_addr = block_start_addr + ((uintptr_t)stride * (uintptr_t)index);
		hkos_mempool_core_block_t *block = (hkos_mempool_core_block_t *)block_addr;

		block->next = state->head;
		block->pool = cfg->pool_tag;
		block->owner_app_id = cfg->default_owner_id;
		block->data_offset = 0U;
		state->head = block;
	}

	return 1;
}

static inline int hkos_mempool_core_can_alloc(const hkos_mempool_core_cfg_t *cfg,
					      uint32_t size,
					      uint32_t alignment,
					      int use_pool_alignment)
{
	if ((cfg == NULL) || (cfg->block_size < size)) {
		return 0;
	}
	if (use_pool_alignment != 0) {
		return 1;
	}
	if ((alignment == 0U) || ((alignment & (alignment - 1U)) != 0U) ||
	    (alignment > cfg->mem_alignment)) {
		return 0;
	}
	return 1;
}

static inline uint8_t *hkos_mempool_core_alloc(hkos_mempool_core_state_t *state,
					       const hkos_mempool_core_cfg_t *cfg,
					       uint32_t size,
					       uint32_t alignment,
					       int use_pool_alignment)
{
	hkos_mempool_core_block_t *block;
	uint32_t eff_align;
	uint32_t data_offset;
	uint8_t *ret_addr;

	if ((state == NULL) ||
	    (hkos_mempool_core_can_alloc(cfg, size, alignment, use_pool_alignment) == 0)) {
		return NULL;
	}

	block = state->head;
	if (block == NULL) {
		state->failed++;
		return NULL;
	}

	eff_align = (use_pool_alignment != 0) ? cfg->mem_alignment : alignment;
	if ((eff_align == 0U) || ((eff_align & (eff_align - 1U)) != 0U)) {
		return NULL;
	}

	data_offset = hkos_mempool_core_roundup_u32((uint32_t)sizeof(hkos_mempool_core_block_t), eff_align);
	if (data_offset < (uint32_t)sizeof(hkos_mempool_core_block_t)) {
		return NULL;
	}

	state->head = block->next;
	block->next = NULL;
	if (state->available > 0U) {
		state->available--;
	}
	if (state->mininum > state->available) {
		state->mininum = state->available;
	}

	ret_addr = (uint8_t *)block + data_offset;
	(void)memcpy(ret_addr - sizeof(uint32_t), &data_offset, sizeof(uint32_t));
	return ret_addr;
}

static inline int hkos_mempool_core_peek_block(const void *mem,
					       hkos_mempool_core_block_t **out_block,
					       uint32_t *out_data_offset)
{
	uint32_t data_offset = 0U;

	if ((mem == NULL) || ((uintptr_t)mem < sizeof(uint32_t)) ||
	    (((uintptr_t)mem % sizeof(uint32_t)) != 0U)) {
		return 0;
	}

	(void)memcpy(&data_offset, (const uint8_t *)mem - sizeof(uint32_t), sizeof(uint32_t));
	if ((data_offset < (uint32_t)sizeof(hkos_mempool_core_block_t)) ||
	    ((uintptr_t)mem < (uintptr_t)data_offset)) {
		return 0;
	}

	if (out_block != NULL) {
		*out_block = (hkos_mempool_core_block_t *)((uintptr_t)mem - (uintptr_t)data_offset);
	}
	if (out_data_offset != NULL) {
		*out_data_offset = data_offset;
	}
	return 1;
}

static inline int hkos_mempool_core_validate_block(const hkos_mempool_core_cfg_t *cfg,
						   const hkos_mempool_core_block_t *block,
						   uint32_t data_offset)
{
	if ((cfg == NULL) || (block == NULL) || (cfg->block_start == NULL)) {
		return 0;
	}

	return hkos_mempool_validate_block((uintptr_t)block,
					   (uintptr_t)cfg->block_start,
					   cfg->block_count,
					   cfg->block_size,
					   cfg->mem_alignment,
					   (uint32_t)sizeof(hkos_mempool_core_block_t),
					   data_offset);
}

static inline int hkos_mempool_core_free_block(hkos_mempool_core_state_t *state,
					       const hkos_mempool_core_cfg_t *cfg,
					       hkos_mempool_core_block_t *block,
					       uint32_t data_offset)
{
	if ((state == NULL) || (cfg == NULL) || (block == NULL)) {
		return 0;
	}
	if (hkos_mempool_core_validate_block(cfg, block, data_offset) == 0) {
		return 0;
	}
	if (block->pool != cfg->pool_tag) {
		return 0;
	}
	if (hkos_mempool_is_double_free(state->head, block, state->available,
					cfg->block_count, hkos_mempool_core_block_next) != 0) {
		return 0;
	}

	block->next = state->head;
	state->head = block;
	state->available++;
	return 1;
}

static inline int hkos_mempool_core_free(hkos_mempool_core_state_t *state,
					 const hkos_mempool_core_cfg_t *cfg,
					 void *mem)
{
	hkos_mempool_core_block_t *block = NULL;
	uint32_t data_offset = 0U;

	if ((state == NULL) || (cfg == NULL)) {
		return 0;
	}
	if (hkos_mempool_core_peek_block(mem, &block, &data_offset) == 0) {
		return 0;
	}
	return hkos_mempool_core_free_block(state, cfg, block, data_offset);
}

#ifdef __cplusplus
}
#endif

#endif /* HKOS_MEMPOOL_CORE_H */
