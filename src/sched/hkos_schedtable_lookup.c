/*
 * Copyright (c) 2025 Li Auto Inc. and its affiliates
 * Licensed under the Apache License, Version 2.0(the "License");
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
 */

/* Including File */
#include <nuttx/config.h>
#include "hkos_schedtable.h"
#include "hkos_event.h"
#include "hkos_task.h"
#include "hkos_core.h"
#include "hkos_counter.h"
#include "schedtable_cfg.h"
#include "application_cfg.h"
#include "core_cfg.h"

/* Local Macro Definition */
#define SCHED_CHECK_ID(x)                                                                                          \
	((os_schedtable_cfg_ref_table_size != 0UL) && ((x) < os_schedtable_cfg_ref_table_size) &&                      \
	 (os_schedtable_cfg_ref_table[x]->instance->schedtable_id < os_schedtable_cfg_ref_table_size))
#ifndef MIN
#define MIN(_x, _y) (((_x) < (_y)) ? (_x) : (_y))
#endif

#define OS_START_SEC_CODE
#include "hkos_memmap.h"


/* Local Function Implementation */
os_schedtable_inst_t *os_get_sched_table_by_id(ScheduleTableType schedtable_id)
{
	return os_schedtable_cfg_ref_table[schedtable_id]->instance;
}


const os_schedtable_cfg_t *os_get_sched_table_cfg_by_id(ScheduleTableType schedtable_id)
{
	return os_schedtable_cfg_ref_table[schedtable_id];
}


TickType os_get_sched_table_initial_offset(const os_schedtable_inst_t *schtbl_ptr)
{
	const os_schedtable_cfg_t *cfg_ptr = os_get_sched_table_cfg_by_id(schtbl_ptr->schedtable_id);

	return EXPIRE_POINT_GET(cfg_ptr, 0)->offset;
}


TickType os_get_sched_table_max_value(const os_schedtable_inst_t *schtbl_ptr)
{
	ScheduleTableType schedtable_id = schtbl_ptr->schedtable_id;
	return os_schedtable_cfg_ref_table[schedtable_id]->action_config.counter->max_allowed_value;
}


static FUNC(os_status_t, OS_CODE) os_sched_table_check_consistency(const os_schedtable_inst_t *schedtbl_ptr)
{
	const os_schedtable_cfg_t *cfg_ptr = os_get_sched_table_cfg_by_id(schedtbl_ptr->schedtable_id);
	TickType max_allowed_value = os_get_sched_table_max_value(schedtbl_ptr);
	TickType prev_offset = 0U;
	TickType curr_offset = 0U;
	TickType last_offset = 0U;
	TickType offset_diff = 0U;
	TickType final_diff = 0U;
	sint32 i = 0;

	/* Check if expiry points exist */
	if (cfg_ptr->expiry_point_cnt == 0UL) {
		return OS_STATUS_NOT_OK;
	}

	/* Check sync strategy constraints */
	if (cfg_ptr->sync_strategy == IMPLICIT) {
		/* For IMPLICIT sync, duration must equal max_allowed_value + 1 */
		if (cfg_ptr->duration != (max_allowed_value + 1UL)) {
			return OS_STATUS_NOT_OK;
		}
	} else if (cfg_ptr->sync_strategy == EXPLICIT) {
		/* For EXPLICIT sync, duration must not exceed max_allowed_value + 1 */
		if (cfg_ptr->duration > (max_allowed_value + 1UL)) {
			return OS_STATUS_NOT_OK;
		}
	} else {
		/* NO_SYNC strategy: no duration constraint applies */
	}

	/* Validate each expiry point's offset */
	for (i = 0U; i < (sint32)cfg_ptr->expiry_point_cnt; i++) {
		curr_offset = EXPIRE_POINT_GET(cfg_ptr, i)->offset;
		offset_diff = curr_offset - prev_offset;

		/* Check if offset is monotonically increasing */
		if (curr_offset <= prev_offset && i > 0) {
			return OS_STATUS_NOT_OK;
		}

		/* Check if offset difference exceeds max allowed value */
		if (offset_diff > max_allowed_value) {
			return OS_STATUS_NOT_OK;
		}

		prev_offset = curr_offset;
	}

	last_offset = EXPIRE_POINT_GET(cfg_ptr, cfg_ptr->expiry_point_cnt - 1UL)->offset;
	final_diff = cfg_ptr->duration - last_offset;

	/* Final duration must be positive and not exceed max allowed value */
	/* For IMPLICIT sync, final_diff can equal max_allowed_value + 1 when last_offset is 0 */
	if (cfg_ptr->sync_strategy == IMPLICIT) {
		if ((final_diff == 0UL) || (final_diff > (max_allowed_value + 1UL))) {
			return OS_STATUS_NOT_OK;
		}
	} else {
		if ((final_diff == 0UL) || (final_diff > max_allowed_value)) {
			return OS_STATUS_NOT_OK;
		}
	}

	return OS_STATUS_OK;
}


FUNC(os_status_t, OS_CODE) os_sched_table_validity_paras(const os_schedtable_cfg_t *os_schedtable_cfg)
{
	const os_schedtable_inst_t *schedtable_ptr;
	os_status_t os_schedtbl_para_validity_result;

	if (os_schedtable_cfg == NULL) {
		return OS_STATUS_NOT_OK;
	}

	schedtable_ptr = os_schedtable_cfg->instance;

	os_schedtbl_para_validity_result = os_sched_table_check_consistency(schedtable_ptr);
	if (os_schedtbl_para_validity_result != OS_STATUS_OK) {
		return OS_STATUS_NOT_OK;
	}

	return OS_STATUS_OK;
}


FUNC(os_status_t, OS_CODE) get_sched_table_core_id(ScheduleTableType schedtable_id, CoreIdType *core_id_ref)
{
	ApplicationIDType application_id;
	const os_app_cfg_t *application_cfg;
	const os_schedtable_cfg_t *schedtable_cfg_ptr;

	if (UNLIKELY(core_id_ref == NULL)) {
		return OS_STATUS_PARAM_POINTER_2;
	}

	if (UNLIKELY(schedtable_id >= os_schedtable_cfg_ref_table_size)) {
		return OS_STATUS_ID_1;
	}

	schedtable_cfg_ptr = os_schedtable_cfg_ref_table[schedtable_id];

	if (UNLIKELY(schedtable_cfg_ptr == NULL)) {
		return OS_STATUS_ID_1;
	}

	application_id = schedtable_cfg_ptr->app_owner_id;
	if (UNLIKELY(application_id >= os_app_cfg_ref_table_size)) {
		return OS_STATUS_ID_1;
	}

	application_cfg = os_app_cfg_ref_table[application_id];

	if (UNLIKELY(application_cfg == NULL)) {
		return OS_STATUS_ID_1;
	}

	*core_id_ref = application_cfg->core_id;

	return OS_STATUS_OK;
}
#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
