/*
 * Task and event services of the public API surface.
 *
 * One of five units holding the public API syscall wrappers. This file
 * holds the task and event part of the AUTOSAR CP API: activation, termination,
 * chaining, state and id queries, scheduling, tick-based waits, and the event
 * set/wait/clear family.
 *
 * Every function has the same shape: take the gate decision from the gate file,
 * call the in-process implementation or cross with a syscall, then report the
 * detailed status. Nothing here implements scheduling; that is src/sched/.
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


FUNC(CoreIdType, OS_CODE) GetCoreID(void)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		return os_get_core_id();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETCOREID;

		up_syscall(&syscall);

		return syscall.syscall_return_value.return_coreid_type;
	}
#endif
}

FUNC(StatusType, OS_CODE) ActivateTask(TaskType task_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_activate_task(task_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_ACTIVATETASK;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_task_t = task_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_ActivateTask, status, 1, (uintptr_t)task_id);
	return (StatusType)status;
}

FUNC(void, OS_CODE) ActivateTaskAsyn(TaskType task_id)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		(void)os_activate_task_asyn(task_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_ACTIVATETASKASYNC;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_task_t = task_id;

		up_syscall(&syscall);
	}
#endif
}

FUNC(StatusType, OS_CODE) TerminateTask(void)
{
	os_status_t status;

	status = os_terminate_task();

	REPORT_SERVICE_ERROR(OSServiceId_TerminateTask, status, 0);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) ChainTask(TaskType task_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_chain_task(task_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_CHAINTASK;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_task_t = task_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	if (LIKELY(status == OS_STATUS_OK)) {
		status = os_terminate_task();
	}

	REPORT_SERVICE_ERROR(OSServiceId_ChainTask, status, 1, (uintptr_t)task_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) GetTaskID(TaskRefType task_id_ref)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_get_task_id(task_id_ref);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETTASKID;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_task_ref = task_id_ref;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_GetTaskID, status, 1, (uintptr_t)task_id_ref);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) GetApplicationState(ApplicationType app_id, ApplicationStateRefType app_state_ref)
{
	os_status_t status;
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_get_app_state(app_id, app_state_ref);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETAPPLICATIONSTATE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_app_t = app_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_app_state_ref = app_state_ref;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_GetApplicationState, status, 2, (uintptr_t)app_id, (uintptr_t)app_state_ref);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) GetTaskState(TaskType task_id, TaskStateRefType task_state_ref)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_get_task_state(task_id, task_state_ref);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETTASKSTATE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_task_t = task_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_task_state_ref = task_state_ref;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_GetTaskState, status, 2, (uintptr_t)task_id, (uintptr_t)task_state_ref);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) AllowAccess(void)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_allow_access();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_ALLOWACCESS;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_AllowAccess, status, 0);

	return (StatusType)status;
}

FUNC(ApplicationType, OS_CODE) GetApplicationID(void)
{
	ApplicationType app_id = OS_APPLICATION_CNT;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		app_id = os_get_app_id();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETAPPLICATIONID;

		up_syscall(&syscall);

		app_id = syscall.syscall_return_value.return_application_type;
	}
#endif

	return app_id;
}

FUNC(ApplicationType, OS_CODE)  GetCurrentApplicationID(void)
{
	ApplicationType app_id = OS_APPLICATION_CNT;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		app_id = os_get_current_app_id();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETCURRENTAPPLICATIONID;

		up_syscall(&syscall);

		app_id = syscall.syscall_return_value.return_application_type;
	}
#endif

	return app_id;
}

FUNC(StatusType, OS_CODE) Schedule(void)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_schedule();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SCHEDULE;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_Schedule, status, 0);

	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) task_tickdelay(TickType ticks_to_delay)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = hkos_task_tickdelay(ticks_to_delay);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_TASK_TICKDELAY;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_tick_t = ticks_to_delay;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_task_tickdelay, status, 1, (uintptr_t)ticks_to_delay);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) WaitEvent(EventMaskType mask)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_wait_event(mask);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_WAITEVENT;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_event_mask = mask;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_WaitEvent, status, 1, (uintptr_t)mask);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) event_tickwait(EventMaskType mask, TickType ticks_to_wait)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = hkos_event_tickwait(mask, ticks_to_wait);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_EVENT_TICKWAIT;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_event_mask = mask;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_tick_t = ticks_to_wait;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_event_tickwait, status, 2, (uintptr_t)mask, (uintptr_t)ticks_to_wait);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) SetEvent(TaskType task_id, EventMaskType mask)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_set_event(task_id, mask);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SETEVENT;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_task_t = task_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_event_mask = mask;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_SetEvent, status, 2, (uintptr_t)task_id, (uintptr_t)mask);
	return (StatusType)status;
}

FUNC(void, OS_CODE) SetEventAsyn(TaskType task_id, EventMaskType mask)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		(void)os_set_event_asyn(task_id, mask);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SETEVENTASYN;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_task_t = task_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_event_mask = mask;

		up_syscall(&syscall);
	}
#endif
}

FUNC(StatusType, OS_CODE) GetEvent(TaskType task_id, EventMaskRefType mask)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_get_event(task_id, mask);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETEVENT;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_task_t = task_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_event_mask_ref = mask;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_GetEvent, status, 2, (uintptr_t)task_id, (uintptr_t)mask);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) ClearEvent(EventMaskType mask)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_clear_event(mask);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_CLEAREVENT;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_event_mask = mask;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif

	REPORT_SERVICE_ERROR(OSServiceId_ClearEvent, status, 1, (uintptr_t)mask);
	return (StatusType)status;
}

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
