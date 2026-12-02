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


#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
static inline boolean os_schedtable_task_app_inhibited(const os_schedtable_inst_t *schedtable_ptr, TaskType task_id)
{
	const os_task_cfg_t *task_cfg;
	ApplicationIDType app_id;

	if (LIKELY(schedtable_ptr->app_status == 0U)) {
		return FALSE;
	}
	if (UNLIKELY((task_id >= os_task_cfg_ref_table_size) || (os_task_cfg_ref_table[task_id] == NULL_PTR))) {
		return FALSE;
	}
	task_cfg = os_task_cfg_ref_table[task_id];
	if (UNLIKELY(task_cfg->context.app_owner_cfg == NULL_PTR)) {
		return FALSE;
	}
	app_id = GET_APP_ID_BY_TASK_ID(task_id);
	if ((uint32)app_id >= 32U) {
		return FALSE;
	}

	return ((schedtable_ptr->app_status & (1U << (uint32)app_id)) != 0U) ? TRUE : FALSE;
}
#endif

FUNC(os_status_t, OS_CODE) os_start_schedule_table_rel(ScheduleTableType schedtable_id, TickType offset)
{
	os_status_t return_value = OS_STATUS_OK;
	os_schedtable_inst_t *schtbl_ptr;
	const os_schedtable_cfg_t *cfg_ptr;
	TickType max_offset;
	irqlevel_t initial_state;
	CoreIdType core_id = OS_CORE_CNT;
	const os_ctx_cfg_t *cur_context = os_context_get_contexthdl();
	boolean check_result;

	return_value = get_sched_table_core_id(schedtable_id, &core_id);
	if (UNLIKELY((OS_STATUS_OK != return_value) || (((OsObjIndexType)core_id) >= os_core_cfg_ref_table_size))) {
		return OS_STATUS_ID_1;
	}

	if (core_id == os_get_core_id()) {
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_STARTSCHEDULETABLEREL);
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

		schtbl_ptr = os_get_sched_table_by_id(schedtable_id);
		cfg_ptr = os_get_sched_table_cfg_by_id(schtbl_ptr->schedtable_id);

		max_offset = os_get_sched_table_max_value(schtbl_ptr);
		if (UNLIKELY(hkos_schedtable_rel_offset_valid(
				     (uint32_t)offset, (uint32_t)os_get_sched_table_initial_offset(schtbl_ptr),
				     (uint32_t)max_offset) == 0)) {
			return_value = OS_STATUS_VALUE_OUT_OF_RANGE_2;
			return return_value;
		}

		os_int_suspend_kernel(&initial_state);
		if (schtbl_ptr->state != SCHEDULETABLE_STOPPED) {
			os_int_resume_kernel(&initial_state);
			return OS_STATUS_STOPPED;
		}

		os_counter_add_rel_action(&cfg_ptr->action_config,
					  offset + os_get_sched_table_initial_offset(schtbl_ptr));
		schtbl_ptr->state = SCHEDULETABLE_RUNNING;
		os_int_resume_kernel(&initial_state);
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_start_schedule_table_rel((uint32)core_id, schedtable_id, offset);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}


FUNC(os_status_t, OS_CODE) os_start_schedule_table_abs(ScheduleTableType schedtable_id, TickType start)
{
	os_status_t return_value = OS_STATUS_OK;
	os_schedtable_inst_t *schedtbl_ptr;
	const os_schedtable_cfg_t *cfg_ptr;
	irqlevel_t initial_state;
	CoreIdType core_id = OS_CORE_CNT;
	const os_ctx_cfg_t *cur_context = os_context_get_contexthdl();
	boolean check_result;

	return_value = get_sched_table_core_id(schedtable_id, &core_id);
	if (UNLIKELY((OS_STATUS_OK != return_value) || (((OsObjIndexType)core_id) >= os_core_cfg_ref_table_size))) {
		return OS_STATUS_ID_1;
	}

	if (core_id == os_get_core_id()) {
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_STARTSCHEDULETABLEABS);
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

		schedtbl_ptr = os_get_sched_table_by_id(schedtable_id);
		cfg_ptr = os_get_sched_table_cfg_by_id(schedtable_id);

		if (start > os_get_sched_table_max_value(schedtbl_ptr)) {
			return OS_STATUS_VALUE_OUT_OF_RANGE_1;
		}

		os_int_suspend_kernel(&initial_state);

		if (schedtbl_ptr->state != SCHEDULETABLE_STOPPED) {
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
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_start_schedule_table_abs((uint32)core_id, schedtable_id, start);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}


FUNC(os_status_t, OS_CODE) os_start_schedule_table_synchron(ScheduleTableType schedtable_id)
{
	os_schedtable_inst_t *schedtable_ptr;
	const os_schedtable_cfg_t *cfg_ptr;
	irqlevel_t initial_state;
	os_status_t return_value = OS_STATUS_OK;
	CoreIdType core_id = OS_CORE_CNT;
	const os_ctx_cfg_t *cur_context = os_context_get_contexthdl();
	boolean check_result;

	return_value = get_sched_table_core_id(schedtable_id, &core_id);
	if (UNLIKELY((OS_STATUS_OK != return_value) || (((OsObjIndexType)core_id) >= os_core_cfg_ref_table_size))) {
		return OS_STATUS_ID_1;
	}

	if (core_id == os_get_core_id()) {
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_STARTSCHEDULETABLESYNCHRON);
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
		cfg_ptr = os_get_sched_table_cfg_by_id(schedtable_id);

		if (cfg_ptr->sync_strategy != EXPLICIT) {
			return OS_STATUS_SYNC_TYPE_ID;
		}

		os_int_suspend_kernel(&initial_state);

		if (schedtable_ptr->state != SCHEDULETABLE_STOPPED) {
			os_int_resume_kernel(&initial_state);
			return OS_STATUS_STOPPED;
		}

		schedtable_ptr->state = SCHEDULETABLE_WAITING;

		/*Initial variable */
		schedtable_ptr->sync.sync_state = SCHTBL_SYNCSTATUS_NOT_PROVIDED;
		schedtable_ptr->sync.deviation = 0;
		schedtable_ptr->sync.sync_time_stamp = 0;
		schedtable_ptr->sync.counter_time_stamp = 0;
		schedtable_ptr->sync.one_step_adjust = 0;

		os_int_resume_kernel(&initial_state);
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_start_schedule_table_synchron((uint32)core_id, schedtable_id);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}


FUNC(os_status_t, OS_CODE) os_stop_schedule_table(ScheduleTableType schedtable_id)
{
	os_status_t return_value = OS_STATUS_OK;
	os_schedtable_inst_t *schtbl_ptr;
	const os_schedtable_cfg_t *cfg_ptr;
	irqlevel_t initial_state;
	CoreIdType core_id = OS_CORE_CNT;
	const os_ctx_cfg_t *cur_context = os_context_get_contexthdl();
	boolean check_result;

	return_value = get_sched_table_core_id(schedtable_id, &core_id);
	if (UNLIKELY((OS_STATUS_OK != return_value) || (((OsObjIndexType)core_id) >= os_core_cfg_ref_table_size))) {
		return OS_STATUS_ID_1;
	}

	if (core_id == os_get_core_id()) {
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_STOPSCHEDULETABLE);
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

		schtbl_ptr = os_get_sched_table_by_id(schedtable_id);
		cfg_ptr = os_get_sched_table_cfg_by_id(schedtable_id);

		os_int_suspend_kernel(&initial_state);

		if (schtbl_ptr->state == SCHEDULETABLE_STOPPED) {
			os_int_resume_kernel(&initial_state);
			return OS_STATUS_STOPPED_1;
		}

		if ((schtbl_ptr->state == SCHEDULETABLE_RUNNING) ||
		    (schtbl_ptr->state == SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS)) {
			os_counter_delete_action(&cfg_ptr->action_config);
		}

		for (OsObjIndexType pred_idx = 0U; pred_idx < os_schedtable_cfg_ref_table_size; pred_idx++) {
			const os_schedtable_cfg_t *pred_cfg = os_schedtable_cfg_ref_table[pred_idx];

			if ((pred_cfg != NULL_PTR) && (pred_cfg->instance != NULL_PTR) &&
			    (pred_cfg->instance->next == schtbl_ptr)) {
				pred_cfg->instance->next = NULL_PTR;
			}
		}

		if (schtbl_ptr->next != NULL_PTR) {
			schtbl_ptr->next->state = SCHEDULETABLE_STOPPED;
			schtbl_ptr->next->current_expiry_index = 0U;
			schtbl_ptr->next = NULL_PTR;
		}

		schtbl_ptr->current_expiry_index = 0U;
		schtbl_ptr->app_status = 0U;
		schtbl_ptr->app_status_mask = 0U;
		schtbl_ptr->state = SCHEDULETABLE_STOPPED;

		os_int_resume_kernel(&initial_state);

	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_stop_schedule_table((uint32)core_id, schedtable_id);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}


FUNC(os_status_t, OS_CODE)
os_get_schedule_table_status(ScheduleTableType schedtable_id, ScheduleTableStatusRefType ScheduleStatus)
{
	os_status_t return_value = OS_STATUS_OK;
	const os_schedtable_inst_t *schedtable_ptr;
	irqlevel_t initial_state;
	CoreIdType core_id = OS_CORE_CNT;
	const os_ctx_cfg_t *cur_context = os_context_get_contexthdl();
	boolean check_result;

	return_value = get_sched_table_core_id(schedtable_id, &core_id);
	if (UNLIKELY((OS_STATUS_OK != return_value) || (((OsObjIndexType)core_id) >= os_core_cfg_ref_table_size))) {
		return OS_STATUS_ID_1;
	}

	if (core_id == os_get_core_id()) {
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_GETSCHEDULETABLESTATUS);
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

		os_int_suspend_kernel(&initial_state);

		switch (schedtable_ptr->state) {
			case SCHEDULETABLE_STOPPED:
			case SCHEDULETABLE_NEXT:
			case SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS:
			case SCHEDULETABLE_WAITING:
			case SCHEDULETABLE_RUNNING:
				*ScheduleStatus = schedtable_ptr->state;
				break;
			default:
				/* do nothing */
				break;
		}

		os_int_resume_kernel(&initial_state);
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_get_schedule_table_status((uint32)core_id, schedtable_id, ScheduleStatus);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}


FUNC(os_status_t, OS_CODE) os_set_schedule_table_async(ScheduleTableType schedtable_id)
{
	os_status_t return_value = OS_STATUS_OK;
	os_schedtable_inst_t *schedtable_ptr;
	irqlevel_t initial_state;
	CoreIdType core_id = OS_CORE_CNT;
	const os_ctx_cfg_t *cur_context = os_context_get_contexthdl();
	boolean check_result;

	return_value = get_sched_table_core_id(schedtable_id, &core_id);
	if (UNLIKELY((OS_STATUS_OK != return_value) || (((OsObjIndexType)core_id) >= os_core_cfg_ref_table_size))) {
		return OS_STATUS_ID_1;
	}

	if (core_id == os_get_core_id()) {
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_SETSCHEDULETABLEASYNC);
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

		os_int_suspend_kernel(&initial_state);

		if (UNLIKELY((schedtable_ptr->state != SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS) &&
			     (schedtable_ptr->state != SCHEDULETABLE_RUNNING))) {
			os_int_resume_kernel(&initial_state);
			return OS_STATUS_STOPPED_1;
		}

		schedtable_ptr->state = SCHEDULETABLE_RUNNING;

		os_int_resume_kernel(&initial_state);
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_set_schedule_table_async((uint32)core_id, schedtable_id);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}


FUNC(void, OS_CODE) schedule_table_action_callback(struct hrtimer_s *hrtimer)
{
	const os_action_cfg_t *action = (const os_action_cfg_t *)(hrtimer->arg);
	const os_schedtable_cfg_t *cfg_ptr = OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR(action);
	os_schedtable_inst_t *schedtable_ptr = cfg_ptr->instance;

	if ((schedtable_ptr->state == SCHEDULETABLE_RUNNING) ||
	    (schedtable_ptr->state == SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS)) {
		ScheduleTableType sid = schedtable_ptr->schedtable_id;

		cfg_ptr = os_get_sched_table_cfg_by_id(sid);
		if (schedtable_ptr->current_expiry_index < cfg_ptr->expiry_point_cnt) {
			const os_schedtable_expiry_point_t *exp_point;
			uint32 i;

			exp_point = EXPIRE_POINT_GET(cfg_ptr, schedtable_ptr->current_expiry_index);

			for (i = 0U; i < (uint32_t)exp_point->task_list_cnt; i++) {
				TaskType task_id = exp_point->task_list[i];
				os_status_t act_status;

#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
				if (os_schedtable_task_app_inhibited(schedtable_ptr, task_id) == TRUE) {
					continue;
				}
#endif
				act_status = os_activate_task_asyn(task_id);
				if (UNLIKELY(act_status != OS_STATUS_OK)) {
					REPORT_SERVICE_ERROR(OSServiceId_ActivateTask, act_status, 1,
							     (uintptr_t)task_id);
				}
			}

			for (i = 0U; i < (uint32_t)exp_point->event_list_cnt; i++) {
				TaskType task_id = exp_point->event_list[i].task;
				os_event_mask_t mask = exp_point->event_list[i].mask;
				os_status_t evt_status;

#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
				if (os_schedtable_task_app_inhibited(schedtable_ptr, task_id) == TRUE) {
					continue;
				}
#endif
				evt_status = os_set_event_asyn(task_id, mask);
				if (UNLIKELY(evt_status != OS_STATUS_OK)) {
					REPORT_SERVICE_ERROR(OSServiceId_SetEvent, evt_status, 2, (uintptr_t)task_id,
							     (uintptr_t)mask);
				}
			}
		}

		os_update_sched_table_state(schedtable_ptr);
	}
}

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
