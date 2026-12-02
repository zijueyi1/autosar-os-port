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


boolean os_sched_table_is_next_sync_point(const os_schedtable_inst_t *stbl,
							const os_schedtable_cfg_t *cfg_ptr)
{
	/* The tail node will not adjust the virtual tail node */
	if (stbl->current_expiry_index == (cfg_ptr->expiry_point_cnt - 1U)) {
		return (boolean)FALSE;
	}
	/* Virtual tail node, check if the first node is an explicit synchronization point */
	else if (stbl->current_expiry_index == cfg_ptr->expiry_point_cnt) {
		if ((EXPIRE_POINT_GET(cfg_ptr, 0U)->adjust_expiry_point.max_shorten != 0U) ||
		    (EXPIRE_POINT_GET(cfg_ptr, 0U)->adjust_expiry_point.max_lengthen != 0U)) {
			return (boolean)TRUE;
		} else {
			return (boolean)FALSE;
		}
	}
	/* current_expiry_index range = [0, (cfg_ptr->expiry_point_cnt - 2)] */
	else {
		if ((EXPIRE_POINT_GET(cfg_ptr, (stbl->current_expiry_index + 1U))->adjust_expiry_point.max_shorten !=
		     0U) ||
		    (EXPIRE_POINT_GET(cfg_ptr, (stbl->current_expiry_index + 1U))->adjust_expiry_point.max_lengthen !=
		     0U)) {
			return (boolean)TRUE;
		} else {
			return (boolean)FALSE;
		}
	}
}


static inline TickType os_get_sched_table_max_length_of_next(const os_schedtable_inst_t *stbl,
							     const os_schedtable_cfg_t *cfg_ptr)
{
	/* Tail node will not adjust virtual tail node, direct error */
	if (stbl->current_expiry_index == (cfg_ptr->expiry_point_cnt - 1U)) {
		// ReportFatalError();
		return 0U;
	}
	/* Virtual tail node, check the value of the first node */
	else if (stbl->current_expiry_index == cfg_ptr->expiry_point_cnt) {
		return EXPIRE_POINT_GET(cfg_ptr, 0)->adjust_expiry_point.max_lengthen;
	}
	/* current_expiry_index range = [0, (cfg_ptr->expiry_point_cnt - 2)] */
	else {
		return EXPIRE_POINT_GET(cfg_ptr, (stbl->current_expiry_index + 1U))->adjust_expiry_point.max_lengthen;
	}
}


static inline TickType os_get_sched_table_max_shorten_of_next(const os_schedtable_inst_t *stbl,
							      const os_schedtable_cfg_t *cfg_ptr)
{
	/* Tail node will not adjust virtual tail node, direct error */
	if (stbl->current_expiry_index == (cfg_ptr->expiry_point_cnt - 1U)) {
		// ReportFatalError();
		return 0U;
	}
	/* Virtual tail node, check the value of the first node */
	else if (stbl->current_expiry_index == cfg_ptr->expiry_point_cnt) {
		return EXPIRE_POINT_GET(cfg_ptr, 0)->adjust_expiry_point.max_shorten;
	}
	/* current_expiry_index range = [0, (cfg_ptr->expiry_point_cnt - 2)] */
	else {
		return EXPIRE_POINT_GET(cfg_ptr, (stbl->current_expiry_index + 1U))->adjust_expiry_point.max_shorten;
	}
}


static inline void os_get_sched_table_sync_update_deviation(const os_schedtable_cfg_t *schedtable_cfg_ptr,
							    os_schedtable_inst_t *schedtable_ptr,
							    TickType sync_time_now)
{
	TickType sync_time_delta;
	TickType sync_time_delta_half_mod;
	TickType sync_time_calculated;
	TickType counter_time_delta;
	TickType counter_time_now;

	TickType duration_half = ((TickType)(schedtable_cfg_ptr->duration / 2U));
	TickType last_counter_timestamp = schedtable_ptr->sync.counter_time_stamp;
	TickType last_sync_timestamp = schedtable_ptr->sync.sync_time_stamp;

	counter_time_now = os_counter_get_user_value(schedtable_cfg_ptr->action_config.counter);

	/****************************** Calculate counter_time_delta ****************************************/
	counter_time_delta = counter_time_now - last_counter_timestamp;
	if (UNLIKELY(counter_time_now < last_counter_timestamp)) { /* counter value overflow scenario */
		counter_time_delta += (schedtable_cfg_ptr->action_config.counter->max_allowed_value + 1U);
	}

	/*
	* Reason for subtracting only one cycle:
	* last_counter_timestamp is refreshed every schedule table cycle, the difference cannot exceed two Durations,
	* subtraction operation is more efficient than modulo operation
	*/
	if (UNLIKELY(counter_time_delta >= schedtable_cfg_ptr->duration)) {
		counter_time_delta -= schedtable_cfg_ptr->duration;
	}

	/****************************** Calculate sync_time_calculated ***********************************/
	sync_time_calculated = last_sync_timestamp + counter_time_delta;
	if (UNLIKELY(sync_time_calculated >= schedtable_cfg_ptr->duration)) {
		sync_time_calculated -= schedtable_cfg_ptr->duration;
	}

	/****************************** Calculate sync_time_delta ****************************************/
	if (sync_time_now >= sync_time_calculated) {
		sync_time_delta = sync_time_now - sync_time_calculated;
	} else {
		sync_time_delta = (schedtable_cfg_ptr->duration - sync_time_calculated) + sync_time_now;
	}

	/****************************** Calculate sync_time_delta_half_mod ********************************/
	/* Time difference can be positive or negative, sync_time_delta_half_mod range [-DurationHalf, DurationHalf-1] */
	if (sync_time_delta >= duration_half) {
		sync_time_delta_half_mod = sync_time_delta - schedtable_cfg_ptr->duration;
	} else {
		sync_time_delta_half_mod = sync_time_delta;
	}

	/****************************** Calculate deviation *******************************************/
	TickType result = schedtable_ptr->sync.deviation - sync_time_delta_half_mod;

	if ((schedtable_ptr->sync.deviation < duration_half) &&
	    (sync_time_delta_half_mod >= duration_half) &&
	    (result >= duration_half)) {

		/* 1. the deviation is positive
		*  2. the sync_time_delta_half_mod is negative
		*  3. result exceeds the duration_half limit ,then move the result to negative part
		*/
		result -= schedtable_cfg_ptr->duration;
	} else if ((schedtable_ptr->sync.deviation >= duration_half) &&
		   (sync_time_delta_half_mod < duration_half) &&
		   ((-result) > duration_half)) {

		/* 1. the deviation is negative
		*  2. the duration_half is positive
		*  3. calculation result exceeds negative duration_half，then move the result to positive part
		*/
		result += schedtable_cfg_ptr->duration;
	} else {
		/* nothing to do */
	}

	schedtable_ptr->sync.deviation = result;

	/****************************** Record the current time for next calculation ****************************************/
	schedtable_ptr->sync.counter_time_stamp = counter_time_now;
	schedtable_ptr->sync.sync_time_stamp = sync_time_now;
}


static inline void os_get_sched_table_sync_update_status(const os_schedtable_cfg_t *schedtable_cfg_ptr)
{
	os_schedtable_inst_t *schedtable_ptr = schedtable_cfg_ptr->instance;

	if (schedtable_ptr->sync.sync_state == SCHTBL_SYNCSTATUS_PROVIDED) {
		if (schedtable_ptr->sync.deviation <= schedtable_cfg_ptr->precision) {
			schedtable_ptr->state = SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS;
		} else if (-(schedtable_ptr->sync.deviation) <= schedtable_cfg_ptr->precision ) {
			schedtable_ptr->state = SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS;
		} else {
			schedtable_ptr->state = SCHEDULETABLE_RUNNING;
		}
	} else {
		/* sync_state is NOT_PROVIDED — state remains as-is, no update needed */
	}
}


static inline void os_get_sched_table_reduce_deviation(os_schedtable_inst_t *stbl, const os_schedtable_cfg_t *cfg_ptr)
{
	TickType max_length_of_next = os_get_sched_table_max_length_of_next(stbl, cfg_ptr);
	TickType max_shorten_of_next = os_get_sched_table_max_shorten_of_next(stbl, cfg_ptr);
	TickType correction = (TickType)hkos_schedtable_calc_correction((uint32_t)stbl->sync.deviation,
								       (uint32_t)max_length_of_next,
								       (uint32_t)max_shorten_of_next);

	/* Single step deviation for subsequent execution */
	stbl->sync.one_step_adjust = correction;

	/* Record the remaining deviation to be eliminated */
	stbl->sync.deviation -= correction;
}


static inline void os_update_sched_table_sync_timestamp(os_schedtable_inst_t *stbl, const os_schedtable_cfg_t *cfg_ptr)
{
	TickType last_counter_timestamp = stbl->sync.counter_time_stamp;
	TickType last_sync_timestamp = stbl->sync.sync_time_stamp;

	TickType counter_time_now = os_counter_get_user_value(cfg_ptr->action_config.counter);

	/****************************** Calculate diff_counter ****************************************/
	TickType diff_counter = counter_time_now - last_counter_timestamp;

	if (counter_time_now < last_counter_timestamp) { /* Overflow scenario */
		diff_counter += (cfg_ptr->action_config.counter->max_allowed_value + 1U);
	}

	/*
	* Reason for subtracting only one cycle:
	* last_counter_timestamp is refreshed every schedule table cycle, the difference cannot exceed two Durations,
	* subtraction operation is more efficient than modulo operation
	*/
	if (diff_counter >= cfg_ptr->duration) {
		diff_counter -= cfg_ptr->duration;
	}

	/****************************** Update driving counter ****************************************/
	stbl->sync.counter_time_stamp = counter_time_now;
	stbl->sync.sync_time_stamp = last_sync_timestamp + diff_counter;
	if (stbl->sync.sync_time_stamp >= cfg_ptr->duration) {
		stbl->sync.sync_time_stamp -= cfg_ptr->duration;
	}
}


void os_sched_table_sync_expiry_point(os_schedtable_inst_t *stbl, const os_schedtable_cfg_t *cfg_ptr)
{
	/* Update driving counter */
	os_update_sched_table_sync_timestamp(stbl, cfg_ptr);

	/* Eliminate deviation */
	if (stbl->sync.deviation != 0U) {
		os_get_sched_table_reduce_deviation(stbl, cfg_ptr);
	}

	/* Update schedule table status, external interface SyncScheduleTable may affect status transitions */
	os_get_sched_table_sync_update_status(cfg_ptr);
}


void os_sched_table_sync_expiry_point_zero(os_schedtable_inst_t *stbl, const os_schedtable_cfg_t *cfg_ptr)
{
	/* Update driving counter */
	os_update_sched_table_sync_timestamp(stbl, cfg_ptr);

	/* Update schedule table status, external interface SyncScheduleTable may affect status transitions */
	os_get_sched_table_sync_update_status(cfg_ptr);
}

/* global Function Declaration */
#define OS_START_SEC_CODE
#include "hkos_memmap.h"


FUNC(os_status_t, OS_CODE) os_sync_schedule_table(ScheduleTableType schedtable_id, TickType sync_time_now)
{
	os_status_t return_value = OS_STATUS_OK;
	os_schedtable_inst_t *schedtable_ptr;
	const os_schedtable_cfg_t *schedtable_cfg_ptr;
	TickType startTimeToWait = 0U;
	irqlevel_t initial_state;
	CoreIdType core_id = OS_CORE_CNT;
	const os_ctx_cfg_t *cur_context = os_context_get_contexthdl();
	boolean check_result;

	return_value = get_sched_table_core_id(schedtable_id, &core_id);
	if (UNLIKELY((OS_STATUS_OK != return_value) || (((OsObjIndexType)core_id) >= os_core_cfg_ref_table_size))) {
		return OS_STATUS_ID_1;
	}

	if (core_id == os_get_core_id()) {
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_SYNCSCHEDULETABLE);
		if (UNLIKELY(FALSE == check_result)) {
			return OS_STATUS_CALLEVEL;
		}
		check_result = os_interrupt_is_disabled();
		if (UNLIKELY(TRUE == check_result)) {
			return OS_STATUS_DISABLEDINT;
		}
		if (UNLIKELY(SCHED_CHECK_ID(schedtable_id) == (boolean)FALSE)) {
			return OS_STATUS_ID_1;
		}

#if (CONFIG_RT_FRAMEWORK_ACCESSCHECK == 1)
		if (UNLIKELY(os_app_check_is_accessible(GET_APP_CFG_BY_SCHEDULETABLE_ID \
			(schedtable_id)) != OS_STATUS_OK)) {
			return OS_STATUS_ACCESS_RIGHT;
		}
#endif

		schedtable_ptr = os_get_sched_table_by_id(schedtable_id);
		schedtable_cfg_ptr = os_get_sched_table_cfg_by_id(schedtable_id);
		if (UNLIKELY(schedtable_cfg_ptr->duration == (TickType)0U)) {
			return OS_STATUS_VALUE_OUT_OF_RANGE_2;
		}

		TickType sync_phase = (TickType)hkos_schedtable_sync_phase(
			(uint32_t)sync_time_now, (uint32_t)schedtable_cfg_ptr->duration);

		os_int_suspend_kernel(&initial_state);
		if (UNLIKELY((schedtable_ptr->state == SCHEDULETABLE_STOPPED) || (schedtable_ptr->state == SCHEDULETABLE_NEXT))) {
			os_int_resume_kernel(&initial_state);
			return OS_STATUS_STOPPED;
		}

		switch (schedtable_ptr->state) {
			case SCHEDULETABLE_WAITING:
				schedtable_ptr->sync.deviation = 0;
				schedtable_ptr->sync.sync_time_stamp = sync_phase;
				schedtable_ptr->sync.counter_time_stamp =
					os_counter_get_user_value(schedtable_cfg_ptr->action_config.counter);
				schedtable_ptr->sync.sync_state = SCHTBL_SYNCSTATUS_PROVIDED;
				schedtable_ptr->state = SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS;
				schedtable_ptr->sync.one_step_adjust = 0;

				startTimeToWait = (TickType)hkos_schedtable_sync_wait(
					(uint32_t)sync_time_now, (uint32_t)schedtable_cfg_ptr->duration);

				os_counter_add_rel_action(&schedtable_cfg_ptr->action_config,
							  startTimeToWait +
								  os_get_sched_table_initial_offset(schedtable_ptr));
				break;

			case SCHEDULETABLE_RUNNING:
			case SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS:
				if (schedtable_ptr->sync.sync_state == SCHTBL_SYNCSTATUS_NOT_PROVIDED) {
					schedtable_ptr->sync.sync_state = SCHTBL_SYNCSTATUS_PROVIDED;
				}

				/* Update deviation */
				os_get_sched_table_sync_update_deviation(schedtable_cfg_ptr, schedtable_ptr,
									 sync_phase);
				/* Update status */
				os_get_sched_table_sync_update_status(schedtable_cfg_ptr);

				break;

			default:
				/* do nothing */
				break;
		}

		os_int_resume_kernel(&initial_state);
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_sync_schedule_table((uint32)core_id, schedtable_id, sync_time_now);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}


FUNC(os_status_t, OS_CODE) os_deviate_schedule_table(ScheduleTableType schedtable_id, DeviateType deviate_value)
{
	os_status_t return_value = OS_STATUS_OK;
	os_schedtable_inst_t *schedtable_ptr;
	const os_schedtable_cfg_t *schedtable_cfg_ptr;
	irqlevel_t initial_state;
	CoreIdType core_id = OS_CORE_CNT;
	const os_ctx_cfg_t *cur_context = os_context_get_contexthdl();
	boolean check_result;

	return_value = get_sched_table_core_id(schedtable_id, &core_id);
	if (UNLIKELY((OS_STATUS_OK != return_value) || (((OsObjIndexType)core_id) >= os_core_cfg_ref_table_size))) {
		return OS_STATUS_ID_1;
	}

	if (core_id == os_get_core_id()) {
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_DEVIATESCHEDULETABLE);
		if (UNLIKELY(FALSE == check_result)) {
			return OS_STATUS_CALLEVEL;
		}
		check_result = os_interrupt_is_disabled();
		if (UNLIKELY(TRUE == check_result)) {
			return OS_STATUS_DISABLEDINT;
		}
		if (UNLIKELY(SCHED_CHECK_ID(schedtable_id) == (boolean)FALSE)) {
			return OS_STATUS_ID_1;
		}

#if (CONFIG_RT_FRAMEWORK_ACCESSCHECK == 1)
		if (UNLIKELY(os_app_check_is_accessible(GET_APP_CFG_BY_SCHEDULETABLE_ID \
			(schedtable_id)) != OS_STATUS_OK)) {
			return OS_STATUS_ACCESS_RIGHT;
		}
#endif

		schedtable_ptr = os_get_sched_table_by_id(schedtable_id);
		schedtable_cfg_ptr = os_get_sched_table_cfg_by_id(schedtable_id);

		if (schedtable_cfg_ptr->sync_strategy != EXPLICIT) {
			return OS_STATUS_SYNC_TYPE_ID;
		}

		if (deviate_value > ((DeviateType)0)) {
			if ((TickType)deviate_value > schedtable_cfg_ptr->duration) {
				return OS_STATUS_VALUE_TOO_HIGH_2;
			}
		} else {
			TickType result_inverted = (TickType)(-deviate_value);
			if (result_inverted > schedtable_cfg_ptr->duration) {
				return OS_STATUS_VALUE_TOO_LOW_2;
			}
		}

		os_int_suspend_kernel(&initial_state);

		if ((schedtable_ptr->state == SCHEDULETABLE_STOPPED) ||
		    (schedtable_ptr->state == SCHEDULETABLE_NEXT)) {
			os_int_resume_kernel(&initial_state);
			return OS_STATUS_STOPPED;
		}

		if (schedtable_ptr->sync.sync_state == SCHTBL_SYNCSTATUS_NOT_PROVIDED) {
			schedtable_ptr->sync.sync_state = SCHTBL_SYNCSTATUS_PROVIDED;
		}

		/* Update deviation value */
		schedtable_ptr->sync.deviation = deviate_value;
		schedtable_ptr->sync.one_step_adjust = 0U;
		/* Update driving counter */
		os_update_sched_table_sync_timestamp(schedtable_ptr, schedtable_cfg_ptr);
		/* Update status */
		os_get_sched_table_sync_update_status(schedtable_cfg_ptr);

		os_int_resume_kernel(&initial_state);
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_deviate_schedule_table((uint32)core_id, schedtable_id, deviate_value);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
