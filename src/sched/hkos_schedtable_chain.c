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


FUNC(os_status_t, OS_CODE) os_set_schedule_table_app_id(ScheduleTableType schedtable_id, ApplicationIDType app_id)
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
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_SETSCHEDULETABLEAPPID);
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

		if (UNLIKELY((uint32)app_id >= 32U)) {
			return OS_STATUS_ID_2;
		}

		schedtable_ptr = os_get_sched_table_by_id(schedtable_id);

		os_int_suspend_kernel(&initial_state);

		/* Notify all running schedule tables */
		if ((schedtable_ptr->state == SCHEDULETABLE_RUNNING) ||
		    (schedtable_ptr->state == SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS)) {
			schedtable_ptr->app_status |= 1U << (uint32)app_id;
			schedtable_ptr->app_status_mask =
				hkos_schedtable_app_mask_clear(schedtable_ptr->app_status_mask, (uint32_t)app_id);
		}

		os_int_resume_kernel(&initial_state);
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_set_schedule_table_app_id((uint32)core_id, schedtable_id, app_id);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}


FUNC(os_status_t, OS_CODE) os_clear_schedule_table_app_id(ScheduleTableType schedtable_id, ApplicationIDType app_id)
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
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_CLEARSCHEDULETABLEAPPID);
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

		if (UNLIKELY((uint32)app_id >= 32U)) {
			return OS_STATUS_ID_2;
		}

		schedtable_ptr = os_get_sched_table_by_id(schedtable_id);

		os_int_suspend_kernel(&initial_state);

		schedtable_ptr->app_status =
			hkos_schedtable_app_mask_clear(schedtable_ptr->app_status, (uint32_t)app_id);
		schedtable_ptr->app_status_mask =
			hkos_schedtable_app_mask_clear(schedtable_ptr->app_status_mask, (uint32_t)app_id);

		os_int_resume_kernel(&initial_state);
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_clear_schedule_table_app_id((uint32)core_id, schedtable_id, app_id);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}


FUNC(os_status_t, OS_CODE)
os_next_schedule_table(ScheduleTableType schedule_table_id_from, ScheduleTableType schedule_table_id_to)
{
	os_status_t return_value = OS_STATUS_OK;
	os_schedtable_inst_t *sched_from_ptr;
	os_schedtable_inst_t *sched_to_ptr;
	irqlevel_t initial_state;
	CoreIdType core_id = OS_CORE_CNT;
	const os_ctx_cfg_t *cur_context = os_context_get_contexthdl();
	boolean check_result;

	return_value = get_sched_table_core_id(schedule_table_id_from, &core_id);
	if (UNLIKELY((OS_STATUS_OK != return_value) || (((OsObjIndexType)core_id) >= os_core_cfg_ref_table_size))) {
		return OS_STATUS_ID_1;
	}

	if (core_id == os_get_core_id()) {
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_NEXTSCHEDULETABLE);
		if (UNLIKELY(FALSE == check_result)) {
			return OS_STATUS_CALLEVEL;
		}
		check_result = os_interrupt_is_disabled();
		if (UNLIKELY(TRUE == check_result)) {
			return OS_STATUS_DISABLEDINT;
		}
		if (UNLIKELY(SCHED_CHECK_ID(schedule_table_id_from) == (boolean)FALSE ||
		SCHED_CHECK_ID(schedule_table_id_to) == (boolean)FALSE)) {
			return OS_STATUS_ID_1;
		}

#if (CONFIG_RT_FRAMEWORK_ACCESSCHECK == 1)
		if (UNLIKELY(os_app_check_is_accessible(GET_APP_CFG_BY_SCHEDULETABLE_ID \
			(schedule_table_id_from)) != OS_STATUS_OK)) {
			return OS_STATUS_ACCESS_RIGHT;
		}
		if (UNLIKELY(os_app_check_is_accessible(GET_APP_CFG_BY_SCHEDULETABLE_ID \
			(schedule_table_id_to)) != OS_STATUS_OK)) {
			return OS_STATUS_ACCESS_RIGHT;
		}
#endif

		sched_from_ptr = os_get_sched_table_by_id(schedule_table_id_from);
		sched_to_ptr = os_get_sched_table_by_id(schedule_table_id_to);

		os_int_suspend_kernel(&initial_state);

		if (UNLIKELY((sched_from_ptr->state == SCHEDULETABLE_STOPPED) || (sched_from_ptr->state == SCHEDULETABLE_NEXT))) {
			os_int_resume_kernel(&initial_state);
			return OS_STATUS_STOPPED_1;
		}

		if (UNLIKELY(sched_to_ptr->state != SCHEDULETABLE_STOPPED)) {
			os_int_resume_kernel(&initial_state);
			return OS_STATUS_STOPPED;
		}

		if (UNLIKELY(sched_from_ptr->next != NULL)) {
			sched_from_ptr->next->state = SCHEDULETABLE_STOPPED;
		}

		sched_from_ptr->next = sched_to_ptr;
		sched_to_ptr->state = SCHEDULETABLE_NEXT;
		sched_to_ptr->current_expiry_index = 0;

		os_int_resume_kernel(&initial_state);
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_next_schedule_table((uint32)core_id, schedule_table_id_from, schedule_table_id_to);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}


FUNC(os_status_t, OS_CODE)
os_next_schedule_table_from_stop(ScheduleTableType schedule_table_id_from, ScheduleTableType schedule_table_id_to)
{
	os_status_t return_value = OS_STATUS_OK;
	os_schedtable_inst_t *sched_from_ptr;
	os_schedtable_inst_t *sched_to_ptr;
	irqlevel_t initial_state;
	CoreIdType core_id = OS_CORE_CNT;
	const os_ctx_cfg_t *cur_context = os_context_get_contexthdl();
	boolean check_result;

	return_value = get_sched_table_core_id(schedule_table_id_from, &core_id);
	if (UNLIKELY((OS_STATUS_OK != return_value) || (((OsObjIndexType)core_id) >= os_core_cfg_ref_table_size))) {
		return OS_STATUS_ID_1;
	}

	if (core_id == os_get_core_id()) {
		check_result = os_context_check_curcontext_id(cur_context, OS_CONTEXT_NEXTSCHEDULETABLEFROMSTOP);
		if (UNLIKELY(FALSE == check_result)) {
			return OS_STATUS_CALLEVEL;
		}
		check_result = os_interrupt_is_disabled();
		if (UNLIKELY(TRUE == check_result)) {
			return OS_STATUS_DISABLEDINT;
		}
		if (UNLIKELY(SCHED_CHECK_ID(schedule_table_id_from) == (boolean)FALSE ||
			SCHED_CHECK_ID(schedule_table_id_to) == (boolean)FALSE)) {
			return OS_STATUS_ID_1;
		}

#if (CONFIG_RT_FRAMEWORK_ACCESSCHECK == 1)
		if (UNLIKELY(os_app_check_is_accessible(GET_APP_CFG_BY_SCHEDULETABLE_ID \
			(schedule_table_id_from)) != OS_STATUS_OK)) {
			return OS_STATUS_ACCESS_RIGHT;
		}
		if (UNLIKELY(os_app_check_is_accessible(GET_APP_CFG_BY_SCHEDULETABLE_ID \
			(schedule_table_id_to)) != OS_STATUS_OK)) {
			return OS_STATUS_ACCESS_RIGHT;
		}
#endif

		sched_from_ptr = os_get_sched_table_by_id(schedule_table_id_from);
		sched_to_ptr = os_get_sched_table_by_id(schedule_table_id_to);

		os_int_suspend_kernel(&initial_state);

		if (UNLIKELY(sched_from_ptr->state != SCHEDULETABLE_STOPPED)) {
			os_int_resume_kernel(&initial_state);
			return OS_STATUS_STOPPED_1;
		}

		if (UNLIKELY(sched_to_ptr->state != SCHEDULETABLE_STOPPED)) {
			os_int_resume_kernel(&initial_state);
			return OS_STATUS_STOPPED;
		}

		if (UNLIKELY(sched_from_ptr->next != NULL)) {
			sched_from_ptr->next->state = SCHEDULETABLE_STOPPED;
		}

		sched_from_ptr->next = sched_to_ptr;
		sched_to_ptr->state = SCHEDULETABLE_NEXT;
		sched_to_ptr->current_expiry_index = 0;

		os_int_resume_kernel(&initial_state);
	} else {
#if defined(CONFIG_RT_FRAMEWORK_IPICALL) && (CONFIG_RT_FRAMEWORK_IPICALL == 1)
		return os_ipicall_next_schedule_table_from_stop((uint32)core_id, schedule_table_id_from,
								schedule_table_id_to);
#else
		return OS_STATUS_ID_1;
#endif /* CONFIG_RT_FRAMEWORK_IPICALL */
	}

	return return_value;
}

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
