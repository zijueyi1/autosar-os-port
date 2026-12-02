#include <nuttx/config.h>
#include "Os.h"
#include "hkos_application_internal.h"
#include "hkos_mempool.h"
#include "hkos_arith.h"
#include "hkos_mempool_core.h"
#include "application_cfg.h"
#include "core_cfg.h"
#include "syslog.h"
#include "mempool_cfg.h"

static inline StatusType os_mempool_lock(const os_mempool_cfg_t *mempool_module)
{
	StatusType status = E_OK;

	switch (mempool_module->lock_mode) {
		case OS_MEMPOOLLOCKMODE_NONE:
			/* Do nothing. */
			break;
		case OS_MEMPOOLLOCKMODE_INTERRUPTS:
			/* Disable interrupts. */
			SuspendOSInterrupts();
			break;
#if (CONFIG_RT_FRAMEWORK_SPINLOCK == 1)
		case OS_MEMPOOLLOCKMODE_SPINLOCKS:
			/* Get the spinlock. */
			status = GetSpinlock(mempool_module->spinlock_id);
			break;
#endif /*CONFIG_RT_FRAMEWORK_SPINLOCK == 1*/
		default:
			status = E_OS_VALUE;
			break;
	}

	return status;
}

static inline void os_mempool_unLock(const os_mempool_cfg_t *mempool_module)
{
	switch (mempool_module->lock_mode) {
		case OS_MEMPOOLLOCKMODE_NONE:
			/* Do nothing. */
			break;
		case OS_MEMPOOLLOCKMODE_INTERRUPTS:
			/* Disable interrupts. */
			ResumeOSInterrupts();
			break;
#if (CONFIG_RT_FRAMEWORK_SPINLOCK == 1)
		case OS_MEMPOOLLOCKMODE_SPINLOCKS:
			/* Get the spinlock. */
			/* Concurrent lock has to be prevented by the user. */
			(void)ReleaseSpinlock(mempool_module->spinlock_id);
			break;
#endif /*CONFIG_RT_FRAMEWORK_SPINLOCK == 1*/
		default:
			break;
	}
}

static inline void os_mempool_fill_core_cfg(const os_mempool_cfg_t *mempool,
					    hkos_mempool_core_cfg_t *core_cfg)
{
	core_cfg->pool_tag = (const void *)mempool;
	core_cfg->block_start = mempool->block_start;
	core_cfg->block_count = (uint32_t)mempool->block_count;
	core_cfg->block_size = (uint32_t)mempool->block_size;
	core_cfg->mem_alignment = (uint32_t)mempool->mem_alignment;
	core_cfg->default_owner_id = (uint32_t)OS_APPLICATION_CNT;
}

static inline void os_mempool_state_from_inst(const os_mempool_inst_t *inst,
					      hkos_mempool_core_state_t *state)
{
	state->head = (hkos_mempool_core_block_t *)inst->head;
	state->available = (uint32_t)inst->available;
	state->mininum = (uint32_t)inst->mininum;
	state->failed = (uint32_t)inst->failed;
}

static inline void os_mempool_state_to_inst(const hkos_mempool_core_state_t *state,
					    os_mempool_inst_t *inst)
{
	inst->head = (os_mempool_block_t *)state->head;
	inst->available = (uint32)state->available;
	inst->mininum = (uint32)state->mininum;
	inst->failed = (uint32)state->failed;
}

static inline uint8 *os_mempool_alloc_internal(const os_mempool_module_cfg_t *mempool_module,
					os_mempool_t type,
					uint32 size,
					uint32 alignment,
					boolean use_pool_alignment)
{
	const os_mempool_cfg_t *mempool = NULL_PTR;
	os_mempool_inst_t *mempool_inst = NULL_PTR;
	hkos_mempool_core_cfg_t core_cfg;
	hkos_mempool_core_state_t state;
	uint8 *ret_dddr = NULL_PTR;
	int use_pool_align = (use_pool_alignment != FALSE) ? 1 : 0;

	for (uint32 index = 0; index < mempool_module->pool_count; index++) {
		mempool = mempool_module->pools[index];
		mempool_inst = mempool->obj_desc;
		os_mempool_fill_core_cfg(mempool, &core_cfg);
		if ((mempool->mempool_t == type) &&
		    (hkos_mempool_core_can_alloc(&core_cfg, (uint32_t)size, (uint32_t)alignment,
						 use_pool_align) != 0)) {
			if (os_mempool_lock(mempool) != E_OK) {
				continue;
			}
			os_mempool_state_from_inst(mempool_inst, &state);
			ret_dddr = (uint8 *)hkos_mempool_core_alloc(&state, &core_cfg,
								    (uint32_t)size,
								    (uint32_t)alignment,
								    use_pool_align);
			os_mempool_state_to_inst(&state, mempool_inst);
			os_mempool_unLock(mempool);
			if (LIKELY(ret_dddr != NULL_PTR)) {
				break;
			}
		}
	}
	return ret_dddr;
}

static inline void os_mempool_free_internal(void *mem)
{
	const os_mempool_cfg_t *mempool = NULL_PTR;
	os_mempool_inst_t *mempool_inst = NULL_PTR;
	hkos_mempool_core_block_t *mem_block = NULL_PTR;
	hkos_mempool_core_cfg_t core_cfg;
	hkos_mempool_core_state_t state;
	uint32_t data_offset = 0U;

	if (UNLIKELY(hkos_mempool_core_peek_block(mem, &mem_block, &data_offset) == 0)) {
		return;
	}

	mempool = (const os_mempool_cfg_t *)mem_block->pool;
	if (UNLIKELY((mempool == NULL_PTR) || (mempool->obj_desc == NULL_PTR) || (mempool->block_start == NULL_PTR))) {
		return;
	}

	os_mempool_fill_core_cfg(mempool, &core_cfg);
	if (UNLIKELY(hkos_mempool_core_validate_block(&core_cfg, mem_block, data_offset) == 0)) {
		return;
	}

	mempool_inst = mempool->obj_desc;
	if (os_mempool_lock(mempool) != E_OK) {
		return;
	}

	os_mempool_state_from_inst(mempool_inst, &state);
	if (LIKELY(hkos_mempool_core_free_block(&state, &core_cfg, mem_block, data_offset) != 0)) {
		os_mempool_state_to_inst(&state, mempool_inst);
	}
	os_mempool_unLock(mempool);
}

#define OS_START_SEC_CODE
#include "hkos_memmap.h"

FUNC(void, OS_CODE) os_mempool_init(const os_mempool_cfg_t *mempool)
{
	hkos_mempool_core_cfg_t core_cfg;
	hkos_mempool_core_state_t state;

	if (UNLIKELY((mempool == NULL_PTR) || (mempool->obj_desc == NULL_PTR))) {
		return;
	}

	os_mempool_fill_core_cfg(mempool, &core_cfg);
	(void)hkos_mempool_core_init(&state, &core_cfg);
	os_mempool_state_to_inst(&state, mempool->obj_desc);
}

FUNC(void, OS_CODE) os_private_mempools_init(ApplicationIDType app_id)
{
	if (app_id < OS_APPLICATION_CNT) {
		const os_mempool_cfg_t **mempools = os_private_mempools[app_id];

		if (mempools != NULL_PTR) {
			for (uint32 index = 0; mempools[index] != NULL_PTR; index ++) {
				os_mempool_init(mempools[index]);
			}
		}
	}
}

FUNC(void, OS_CODE) os_global_mempools_init(void)
{
	for (uint32 index = 0; os_global_mempools[index] != NULL_PTR; index++) {
		os_mempool_init(os_global_mempools[index]);
	}
}

FUNC(void, OS_CODE) *os_mempool_alloc(const os_mempool_module_cfg_t *mempool_module,
					os_mempool_t type,
					uint32 size,
					uint32 alignment)
{
	return os_mempool_alloc_internal(mempool_module, type, size, alignment, FALSE);
}

FUNC(void, OS_CODE) *os_mempool_auto_alloc(const os_mempool_module_cfg_t *mempool_module,
					os_mempool_t type,
					uint32 size)
{
	return os_mempool_alloc_internal(mempool_module, type, size, 0U, TRUE);
}

FUNC(void, OS_CODE) os_mempool_free(void *mem, uint32 alignment)
{
	(void)alignment;
	os_mempool_free_internal(mem);
}

FUNC(void, OS_CODE) os_mempool_auto_free(void *mem)
{
	os_mempool_free_internal(mem);
}

FUNC(void, OS_CODE) os_print_mempool_info_by_name(const char *name)
{
	const os_mempool_module_cfg_t *module_cfg = NULL;

	for (uint32 i = 0U; mempool_module_map[i].name != NULL; ++i) {
		if (strcmp(mempool_module_map[i].name, name) == 0U) {
			module_cfg = mempool_module_map[i].ptr;
			break;
		}
	}
	if (module_cfg == NULL) {
		syslog(LOG_DEBUG, "\r\n%sModule not found.\r\n", name);
	} else {
		for (uint32 i = 0U; i < module_cfg->pool_count; ++i) {
			const os_mempool_cfg_t *pool = module_cfg->pools[i];

			if ((pool != NULL) && (pool->obj_desc != NULL)) {
				syslog(LOG_DEBUG, "\n\rModuleName: %s PoolName: %s", name, pool->mempool_name);
				syslog(LOG_DEBUG, "\n\rCount: %lu Size: %lu Type: %u CoreID: %lu Avail: %lu Mininum: %lu Fail: %lu\n\r",
					(unsigned long)pool->block_count,
					(unsigned long)pool->block_size,
					(unsigned int)pool->mempool_t,
					(unsigned long)pool->core_id,
					(unsigned long)pool->obj_desc->available,
					(unsigned long)pool->obj_desc->mininum,
					(unsigned long)pool->obj_desc->failed);
			}
		}
	}
	return;
}
#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
