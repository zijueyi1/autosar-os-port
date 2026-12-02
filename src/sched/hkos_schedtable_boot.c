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
#include "hkos_arith.h"
#include "hkos_error.h"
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

static FUNC(os_status_t, OS_CODE) os_start_scheduletable_rel_startup(ScheduleTableType sid, TickType offset);

static FUNC(os_status_t, OS_CODE) os_start_schedule_table_abs_startup(ScheduleTableType sid, TickType start);

static FUNC(os_status_t, OS_CODE) os_start_schedule_table_synchron_startup(ScheduleTableType schedtable_id);
#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"


FUNC(void, OS_CODE) os_update_sched_table_state(os_schedtable_inst_t *stbl)
{
	TickType delta;
	TickType initial_offset;
	TickType final_offset;
	os_schedtable_inst_t *next_schedtable_ptr;
	const os_schedtable_cfg_t *next_schedtable_cfg_ptr;
	const os_schedtable_cfg_t *cfg_ptr = os_get_sched_table_cfg_by_id(stbl->schedtable_id);

	/* For explicit synchronization schedule tables at each expiry point + virtual tail node, update the synchronization counter */
	if (cfg_ptr->sync_strategy == EXPLICIT) {
		if (os_sched_table_is_next_sync_point(stbl, cfg_ptr) == (boolean)TRUE) {
			/* Next expiry point is an explicit synchronization point */
			os_sched_table_sync_expiry_point(stbl, cfg_ptr);
		} else {
			/* Next expiry point is not an explicit synchronization point */
			os_sched_table_sync_expiry_point_zero(stbl, cfg_ptr);
		}
	}

	if ((stbl->current_expiry_index) == (cfg_ptr->expiry_point_cnt - 1U)) { /* At the last expiry point */
		final_offset = cfg_ptr->duration - EXPIRE_POINT_GET(cfg_ptr, cfg_ptr->expiry_point_cnt - 1UL)->offset;

		/* Tail node does not do explicit synchronization adjustment */
		os_counter_reload_action(&cfg_ptr->action_config, final_offset);
		stbl->current_expiry_index++;
		return;
	}

	if ((stbl->current_expiry_index) == cfg_ptr->expiry_point_cnt) { /* At final offset */
		if (stbl->app_status_mask != 0U) {
			stbl->app_status &= ~(stbl->app_status_mask);
			stbl->app_status_mask = 0U;
		}
		if ((cfg_ptr->repeating == SCHTBL_REPEATING) || (stbl->next != NULL)) {
			if (stbl->next == NULL) {  /* Calculate the first expiry point of a periodic schedule table */

				initial_offset = os_get_sched_table_initial_offset(stbl);

				/* initial_offset and one_step_adjust satisfy the following conditions:
				* 1. delta is only positive
				* 2. one_step_adjust can be positive or negative
				* 3. |delta| > |one_step_adjust|
				*/
				if (stbl->sync.one_step_adjust != 0U) {
					os_counter_reload_action(&cfg_ptr->action_config,
								 initial_offset + stbl->sync.one_step_adjust);
					stbl->sync.one_step_adjust = 0U;
				} else {
					os_counter_reload_action(&cfg_ptr->action_config, initial_offset);
				}
			} else { /* Next schedule table */
				next_schedtable_ptr = stbl->next;
				stbl->next = NULL_PTR;

				initial_offset = os_get_sched_table_initial_offset(next_schedtable_ptr);
				stbl->state = SCHEDULETABLE_STOPPED;
				next_schedtable_ptr->state = SCHEDULETABLE_RUNNING;
				next_schedtable_cfg_ptr = os_get_sched_table_cfg_by_id(next_schedtable_ptr->schedtable_id);

				os_counter_add_rel_action(&next_schedtable_cfg_ptr->action_config, initial_offset);
			}
		} else {
			stbl->state = SCHEDULETABLE_STOPPED;
		}
		stbl->current_expiry_index = 0;
	} else { /* Calculate between multiple expiry points in a schedule table */
		delta = EXPIRE_POINT_GET(cfg_ptr, stbl->current_expiry_index + 1UL)->offset -
			EXPIRE_POINT_GET(cfg_ptr, stbl->current_expiry_index)->offset;

		/* delta and one_step_adjust satisfy the following conditions:
		* 1. delta is only positive
		* 2. one_step_adjust can be positive or negative
		* 3. |delta| > |one_step_adjust|
		*/
		if (stbl->sync.one_step_adjust != 0U) {
			os_counter_reload_action(&cfg_ptr->action_config, delta + stbl->sync.one_step_adjust);
			stbl->sync.one_step_adjust = 0U;
		} else {
			os_counter_reload_action(&cfg_ptr->action_config, delta);
		}

		stbl->current_expiry_index++;
	}

	return;
}


static FUNC(os_status_t, OS_CODE) os_start_scheduletable_rel_startup(ScheduleTableType sid, TickType offset)
{
	os_status_t return_value = OS_STATUS_OK;
	os_schedtable_inst_t *schtbl_ptr;
	const os_schedtable_cfg_t *cfg_ptr;
	TickType max_offset;
	irqlevel_t initial_state;

	if (SCHED_CHECK_ID(sid) == (boolean)FALSE) {
		return OS_STATUS_ID_1;
	}

	schtbl_ptr = os_get_sched_table_by_id(sid);
	cfg_ptr = os_get_sched_table_cfg_by_id(sid);

	/* EXPLICIT or IMPLICIT */
	if (UNLIKELY(cfg_ptr->sync_strategy == IMPLICIT)) {
		return OS_STATUS_ID_1;
	}

	max_offset = os_get_sched_table_max_value(schtbl_ptr);
	if (UNLIKELY(hkos_schedtable_rel_offset_valid(
			     (uint32_t)offset, (uint32_t)os_get_sched_table_initial_offset(schtbl_ptr),
			     (uint32_t)max_offset) == 0)) {
		return OS_STATUS_VALUE_OUT_OF_RANGE_2;
	}

	os_int_suspend_kernel(&initial_state);

	if (UNLIKELY(schtbl_ptr->state != SCHEDULETABLE_STOPPED)) {
		os_int_resume_kernel(&initial_state);
		return OS_STATUS_STOPPED;
	}

	/* calculate the expire value.. */
	os_counter_add_rel_action(&cfg_ptr->action_config, offset + os_get_sched_table_initial_offset(schtbl_ptr));
	schtbl_ptr->state = SCHEDULETABLE_RUNNING;

	os_int_resume_kernel(&initial_state);

	return return_value;
}


static FUNC(os_status_t, OS_CODE) os_start_schedule_table_abs_startup(ScheduleTableType sid, TickType start)
{
	os_status_t return_value = OS_STATUS_OK;
	os_schedtable_inst_t *schedtbl_ptr;
	const os_schedtable_cfg_t *cfg_ptr;
	irqlevel_t initial_state;

	if (UNLIKELY(SCHED_CHECK_ID(sid) == (boolean)FALSE)) {
		return OS_STATUS_ID_1;
	}

	schedtbl_ptr = os_get_sched_table_by_id(sid);
	cfg_ptr = os_get_sched_table_cfg_by_id(sid);

	if (UNLIKELY(start > os_get_sched_table_max_value(schedtbl_ptr))) {
		return OS_STATUS_VALUE_TOO_HIGH_1;
	}

	os_int_suspend_kernel(&initial_state);

	if (UNLIKELY(schedtbl_ptr->state != SCHEDULETABLE_STOPPED)) {
		os_int_resume_kernel(&initial_state);
		return OS_STATUS_STOPPED;
	}

	os_counter_add_abs_action(&cfg_ptr->action_config,
				  os_counter_add(start, os_get_sched_table_initial_offset(schedtbl_ptr),
						 os_get_sched_table_max_value(schedtbl_ptr)));

	if (cfg_ptr->sync_strategy == IMPLICIT) {
		schedtbl_ptr->state = SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS;
	} else {
		schedtbl_ptr->state = SCHEDULETABLE_RUNNING;
	}

	os_int_resume_kernel(&initial_state);

	return return_value;
}


static FUNC(os_status_t, OS_CODE) os_start_schedule_table_synchron_startup(ScheduleTableType schedtable_id)
{
	os_schedtable_inst_t *schedtable_ptr;
	const os_schedtable_cfg_t *schedtable_cfg_ptr;
	irqlevel_t initial_state;

	os_status_t return_value = OS_STATUS_OK;

	if (UNLIKELY(os_interrupt_is_disabled() == (boolean)TRUE)) {
		return OS_STATUS_DISABLEDINT;
	}
	if (UNLIKELY(SCHED_CHECK_ID(schedtable_id) == (boolean)FALSE)) {
		return OS_STATUS_ID_1;
	}
	schedtable_ptr = os_get_sched_table_by_id(schedtable_id);
	schedtable_cfg_ptr = os_get_sched_table_cfg_by_id(schedtable_id);
	if (UNLIKELY(schedtable_cfg_ptr->sync_strategy != EXPLICIT)) {
        return OS_STATUS_SYNC_TYPE_ID;
    }

	os_int_suspend_kernel(&initial_state);

	if (UNLIKELY(schedtable_ptr->state != SCHEDULETABLE_STOPPED)) {
		os_int_resume_kernel(&initial_state);
		return OS_STATUS_STOPPED;
	}

	schedtable_ptr->state = SCHEDULETABLE_WAITING;

	os_int_resume_kernel(&initial_state);

	return return_value;
}


FUNC(void, OS_CODE)
os_schedule_table_init(const os_schedtable_cfg_t *const os_schedtable_cfg_table[], OsObjIndexType size)
{
	OsObjIndexType index;
	const os_schedtable_cfg_t *schdtable_cfg;
	os_counter_inst_t *counter_ptr;
	os_schedtable_inst_t *schtbl_ptr;
	os_status_t os_schedtable_init_result;
	const os_app_cfg_t *application_cfg = NULL;
	CoreIdType core_id = os_get_core_id();

	if ((os_schedtable_cfg_table == NULL) || (size == 0U)) {
		return;
	}

	/* Initialize all schedule table IDs (maintain global consistency) */
	for (index = 0U; index < size; index++) {
		schdtable_cfg = (const os_schedtable_cfg_t *)os_schedtable_cfg_table[index];
		schtbl_ptr = os_schedtable_cfg_table[index]->instance;
		schtbl_ptr->schedtable_id = schdtable_cfg->schedtable_id;
		schtbl_ptr->app_status = 0U;
		schtbl_ptr->app_status_mask = 0U;
	}

	/* Connect schedule tables to counters - only process tables for current core */
	for (ScheduleTableType i = 0U; i < size; i++) {
		schdtable_cfg = os_schedtable_cfg_table[i];
		application_cfg = os_app_cfg_ref_table[schdtable_cfg->app_owner_id];

		/* Skip schedule tables not belonging to current core */
		if (application_cfg->core_id != core_id) {
			continue;
		}

		os_schedtable_init_result = os_sched_table_validity_paras(os_schedtable_cfg_table[i]);
		if (os_schedtable_init_result != OS_STATUS_OK) {
			os_schedtable_cfg_table[i]->instance->schedtable_id = (uint16)OS_SCHED_TABLE_CNT;
			continue;
		}

		schtbl_ptr = os_schedtable_cfg_table[i]->instance;
		counter_ptr = schdtable_cfg->action_config.counter->obj_desc;
		schtbl_ptr->list_schedtable_node = counter_ptr->schedtable_list_first;
		counter_ptr->schedtable_list_first = schtbl_ptr;
	}

	/* Initialize auto-start schedule tables - only process tables for current core */
	for (ScheduleTableType j = 0U; j < size; j++) {
		schdtable_cfg = os_schedtable_cfg_table[j];
		application_cfg = os_app_cfg_ref_table[schdtable_cfg->app_owner_id];

		/* Skip schedule tables not belonging to current core */
		if (application_cfg->core_id != core_id) {
			continue;
		}

		const os_schedtable_autostart_t *autostart_ptr = &(schdtable_cfg->autostart);

		if (autostart_ptr->autostart_mode == TRUE) {
			os_status_t autostart_status = OS_STATUS_OK;

			if (autostart_ptr->type == SCHTBL_AUTOSTART_ABSOLUTE) {
				autostart_status = os_start_schedule_table_abs_startup(
					schdtable_cfg->schedtable_id, autostart_ptr->offset);
				if (UNLIKELY(autostart_status != OS_STATUS_OK)) {
					REPORT_SERVICE_ERROR(OSServiceId_StartScheduleTableAbs, autostart_status, 2,
							     (uintptr_t)schdtable_cfg->schedtable_id,
							     (uintptr_t)autostart_ptr->offset);
				}
			} else if (autostart_ptr->type == SCHTBL_AUTOSTART_RELATIVE) {
				autostart_status = os_start_scheduletable_rel_startup(
					schdtable_cfg->schedtable_id, autostart_ptr->offset);
				if (UNLIKELY(autostart_status != OS_STATUS_OK)) {
					REPORT_SERVICE_ERROR(OSServiceId_StartScheduleTableRel, autostart_status, 2,
							     (uintptr_t)schdtable_cfg->schedtable_id,
							     (uintptr_t)autostart_ptr->offset);
				}
			} else if (autostart_ptr->type == SCHTBL_AUTOSTART_SYNCHRONE) {
				autostart_status =
					os_start_schedule_table_synchron_startup(schdtable_cfg->schedtable_id);
				if (UNLIKELY(autostart_status != OS_STATUS_OK)) {
					REPORT_SERVICE_ERROR(OSServiceId_StartScheduleTableSynchron, autostart_status,
							     1, (uintptr_t)schdtable_cfg->schedtable_id);
				}
			} else {
				/* do nothing */
			}
		}
	}
}


FUNC(void, OS_CODE) os_schedule_table_kill(const os_schedtable_cfg_t *const schedtable_ref)
{
	os_stop_schedule_table(schedtable_ref->schedtable_id);
}

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
