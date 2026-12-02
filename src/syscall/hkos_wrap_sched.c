/*
 * Schedule-table services of the public API surface.
 *
 * One of five units holding the public API syscall wrappers. This file is
 * the AUTOSAR CP schedule-table API and nothing else: start (relative, absolute,
 * synchronous, asynchronous), stop, chaining, application-id masking, status and
 * the two time-synchronisation services.
 *
 * The implementations are in src/sched/hkos_schedtable_*; this file only owns the
 * gate decision and the status translation.
 */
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
#include <nuttx/config.h>
#include <nuttx/irq.h>
#include "Os.h"
#include "hkos_core.h"
#include "hkos_task.h"
#include "hkos_event.h"
#include "hkos_interrupt.h"
#include "hkos_error.h"
#include "hkos_wrap_internal.h"
#if defined(CONFIG_RT_FRAMEWORK_SCHTBL) && (CONFIG_RT_FRAMEWORK_SCHTBL == 1)
#include "hkos_schedtable.h"
#endif
#if defined(CONFIG_RT_FRAMEWORK_SPINLOCK) && (CONFIG_RT_FRAMEWORK_SPINLOCK == 1)
#include "hkos_spinlock.h"
#endif
#if defined(CONFIG_RT_FRAMEWORK_RESOURCE) && (CONFIG_RT_FRAMEWORK_RESOURCE == 1)
#include "hkos_resource.h"
#endif
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
#include "hkos_syscall_internal.h"
#endif
#if defined(CONFIG_RT_FRAMEWORK_COUNTER) && (CONFIG_RT_FRAMEWORK_COUNTER == 1)
#include "hkos_counter.h"
#endif
#if defined(CONFIG_RT_FRAMEWORK_IOC) && (CONFIG_RT_FRAMEWORK_IOC == 1)
#include "hkos_ioc.h"
#endif
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
#include "hkos_application.h"
#include "application_cfg.h"
#endif

#define OS_START_SEC_CODE
#include "hkos_memmap.h"

#if defined(CONFIG_RT_FRAMEWORK_SCHTBL) && (CONFIG_RT_FRAMEWORK_SCHTBL == 1)
FUNC(StatusType, OS_CODE) StartScheduleTableRel(ScheduleTableType schedtable_id, TickType Offset)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_start_schedule_table_rel(schedtable_id, Offset);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_STARTSCHEDULETABLEREL;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = schedtable_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_uint32_t = Offset;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_StartScheduleTableRel, status, 2, (uintptr_t)schedtable_id, (uintptr_t)Offset);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) StartScheduleTableAbs(ScheduleTableType schedtable_id, TickType start)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_start_schedule_table_abs(schedtable_id, start);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_STARTSCHEDULETABLEABS;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = schedtable_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_uint32_t = start;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_StartScheduleTableAbs, status, 2, (uintptr_t)schedtable_id, (uintptr_t)start);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) StartScheduleTableSynchron(ScheduleTableType schedtable_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_start_schedule_table_synchron(schedtable_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_STARTSCHEDULETABLESYNCHRON;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = schedtable_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_StartScheduleTableSynchron, status, 1, (uintptr_t)schedtable_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) StopScheduleTable(ScheduleTableType schedtable_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_stop_schedule_table(schedtable_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_STOPSCHEDULETABLE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = schedtable_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_StopScheduleTable, status, 1, (uintptr_t)schedtable_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) SetScheduleTableAppId(ScheduleTableType schedtable_id, ApplicationIDType app_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_set_schedule_table_app_id(schedtable_id, app_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SETSCHEDULETABLEAPPID;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = schedtable_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_applicationid = app_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_SetScheduleTableAppId, status, 2, (uintptr_t)schedtable_id, (uintptr_t)app_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) ClearScheduleTableAppId(ScheduleTableType schedtable_id, ApplicationIDType app_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_clear_schedule_table_app_id(schedtable_id, app_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_CLEARSCHEDULETABLEAPPID;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = schedtable_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_applicationid = app_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_ClearScheduleTableAppId, status, 2, (uintptr_t)schedtable_id,
			     (uintptr_t)app_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) NextScheduleTable(ScheduleTableType curr_schedtable_id, ScheduleTableType next_schedtable_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_next_schedule_table(curr_schedtable_id, next_schedtable_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_NEXTSCHEDULETABLE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = curr_schedtable_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_scheduletable = next_schedtable_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_NextScheduleTable, status, 2, (uintptr_t)curr_schedtable_id,
			     (uintptr_t)next_schedtable_id);

	return (StatusType)status;
}

FUNC(StatusType, OS_CODE)
NextScheduleTableFromStop(ScheduleTableType curr_schedtable_id, ScheduleTableType next_schedtable_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_next_schedule_table_from_stop(curr_schedtable_id, next_schedtable_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_NEXTSCHEDULETABLEFROMSTOP;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = curr_schedtable_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_scheduletable = next_schedtable_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_NextScheduleTableFromStop, status, 2, (uintptr_t)curr_schedtable_id,
			     (uintptr_t)next_schedtable_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) SyncScheduleTable(ScheduleTableType schedtable_id, TickType tick_value)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_sync_schedule_table(schedtable_id, tick_value);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SYNCSCHEDULETABLE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = schedtable_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_tick_t = tick_value;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_SyncScheduleTable, status, 2, (uintptr_t)schedtable_id, (uintptr_t)tick_value);

	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) DeviateScheduleTable(ScheduleTableType schedtable_id, DeviateType deviate_value)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_deviate_schedule_table(schedtable_id, deviate_value);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_DEVIATESCHEDULETABLE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = schedtable_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_deviate = deviate_value;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_DeviateScheduleTable, status, 2, (uintptr_t)schedtable_id,
			     (uintptr_t)deviate_value);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) GetScheduleTableStatus(ScheduleTableType schedtable_id, ScheduleTableStatusRefType StatusRef)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_get_schedule_table_status(schedtable_id, StatusRef);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETSCHEDULETABLESTATUS;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = schedtable_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_scheduletable_status_ref = StatusRef;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_GetScheduleTableStatus, status, 2, (uintptr_t)schedtable_id,
			     (uintptr_t)StatusRef);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) SetScheduleTableAsync(ScheduleTableType schedtable_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_set_schedule_table_async(schedtable_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SETSCHEDULETABLEASYNC;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_scheduletable = schedtable_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_SetScheduleTableAsync, status, 1, (uintptr_t)schedtable_id);
	return (StatusType)status;
}

#endif /* CONFIG_RT_FRAMEWORK_SCHTBL */

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
