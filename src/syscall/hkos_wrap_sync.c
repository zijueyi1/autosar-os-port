/*
 * Synchronisation, interrupt and counter services of the public API surface.
 *
 * One of five units holding the public API syscall wrappers. Three groups
 * that share a property: they are the services a task calls to influence
 * concurrency rather than to change its own state - spinlock acquire and release
 * in both the exclusive and the read/write forms, the five interrupt
 * disable/enable pairs, resource acquire and release, and the counter services.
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

#if defined(CONFIG_RT_FRAMEWORK_SPINLOCK) && (CONFIG_RT_FRAMEWORK_SPINLOCK == 1)
FUNC(StatusType, OS_CODE) GetSpinlock(SpinlockIdType spinlock_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_get_spinlock(spinlock_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETSPINLOCK;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_spinlock = spinlock_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_GetSpinlock, status, 1, (uintptr_t)spinlock_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) ReleaseSpinlock(SpinlockIdType spinlock_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_release_spinlock(spinlock_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_RELEASESPINLOCK;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_spinlock = spinlock_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_ReleaseSpinlock, status, 1, (uintptr_t)spinlock_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) TryToGetSpinlock(SpinlockIdType spinlock_id, TryToGetSpinlockType *success)
{
	os_status_t status;
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_try_to_get_spinlock(spinlock_id, success);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_TRYTOGETSPINLOCK;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_spinlock = spinlock_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_try_to_get_spinlock_ref = success;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_TryToGetSpinlock, status, 2, (uintptr_t)spinlock_id, (uintptr_t)success);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) GetSpinlockRead(SpinlockIdType spinlock_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_get_spinlock_read(spinlock_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETSPINLOCKREAD;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_spinlock = spinlock_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_GetSpinlock, status, 1, (uintptr_t)spinlock_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) GetSpinlockWrite(SpinlockIdType spinlock_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_get_spinlock_write(spinlock_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETSPINLOCKWRITE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_spinlock = spinlock_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_GetSpinlock, status, 1, (uintptr_t)spinlock_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) ReleaseSpinlockRead(SpinlockIdType spinlock_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_release_spinlock_read(spinlock_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_RELEASESPINLOCKREAD;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_spinlock = spinlock_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_ReleaseSpinlock, status, 1, (uintptr_t)spinlock_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) ReleaseSpinlockWrite(SpinlockIdType spinlock_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_release_spinlock_write(spinlock_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_RELEASESPINLOCKWRITE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_spinlock = spinlock_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_ReleaseSpinlock, status, 1, (uintptr_t)spinlock_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) TryToGetSpinlockRead(SpinlockIdType spinlock_id, TryToGetSpinlockType *success)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_try_to_get_spinlock_read(spinlock_id, success);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_TRYTOGETSPINLOCKREAD;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_spinlock = spinlock_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_try_to_get_spinlock_ref = success;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_TryToGetSpinlock, status, 2, (uintptr_t)spinlock_id, (uintptr_t)success);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) TryToGetSpinlockWrite(SpinlockIdType spinlock_id, TryToGetSpinlockType *success)
{
	os_status_t status;
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		status = os_try_to_get_spinlock_write(spinlock_id, success);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_TRYTOGETSPINLOCKWRITE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_spinlock = spinlock_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_try_to_get_spinlock_ref = success;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_TryToGetSpinlock, status, 2, (uintptr_t)spinlock_id, (uintptr_t)success);
	return (StatusType)status;
}

#endif /* CONFIG_RT_FRAMEWORK_SPINLOCK */

FUNC(void, OS_CODE) DisableAllInterrupts(void)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		os_disable_all_interrupts();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_DISABLEALLINTERRUPTS;
		up_syscall(&syscall);
	}
#endif
}

FUNC(void, OS_CODE) EnableAllInterrupts(void)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		os_enable_all_interrupts();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_ENABLEALLINTERRUPTS;
		up_syscall(&syscall);
	}
#endif
}

FUNC(void, OS_CODE) SuspendAllInterrupts(void)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		os_suspend_all_interrupts();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SUSPENDALLINTERRUPTS;
		up_syscall(&syscall);
	}
#endif
}

FUNC(void, OS_CODE) ResumeAllInterrupts(void)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		os_resume_all_interrupts();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_RESUMEALLINTERRUPTS;
		up_syscall(&syscall);
	}
#endif
}

FUNC(void, OS_CODE) SuspendOSInterrupts(void)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		os_suspend_os_interrupts();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SUSPENDOSINTERRUPTS;
		up_syscall(&syscall);
	}
#endif
}

FUNC(void, OS_CODE) ResumeOSInterrupts(void)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		os_resume_os_interrupts();
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_RESUMEOSINTERRUPTS;
		up_syscall(&syscall);
	}
#endif
}

#if defined(CONFIG_RT_FRAMEWORK_RESOURCE) && (CONFIG_RT_FRAMEWORK_RESOURCE == 1)
FUNC(StatusType, OS_CODE) GetResource(ResourceType resource_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		status = os_get_resource(resource_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETRESOURCE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_resource = resource_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_GetResource, status, 1, (uintptr_t)resource_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) ReleaseResource(ResourceType resource_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		status = os_release_resource(resource_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_RELEASERESOURCE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_resource = resource_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_ReleaseResource, status, 1, (uintptr_t)resource_id);
	return (StatusType)status;
}
#endif /* CONFIG_RT_FRAMEWORK_RESOURCE */

#if defined(CONFIG_RT_FRAMEWORK_COUNTER) && (CONFIG_RT_FRAMEWORK_COUNTER == 1)
FUNC(StatusType, OS_CODE) GetCounterValue(CounterType counter_id, TickRefType tick_value)
{
	os_status_t status;
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		status = os_counter_get_value(counter_id, tick_value);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETCOUNTERVALUE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_counter_type = counter_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_tick_ref_type = tick_value;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_GetCounterValue, status, 2, (uintptr_t)counter_id, (uintptr_t)tick_value);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) GetElapsedValue(CounterType counter_id, TickRefType pre_value, TickRefType elapsed_value)
{
	os_status_t status;
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		status = os_counter_get_elapsed_value(counter_id, pre_value, elapsed_value);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_GETELAPSEDVALUE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_counter_type = counter_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_tick_ref_type = pre_value;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_3].param_tick_ref_type = elapsed_value;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_GetElapsedValue, status, 3, (uintptr_t)counter_id, (uintptr_t)pre_value,
			     (uintptr_t)elapsed_value);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) IncrementCounter(CounterType counter_id)
{
	os_status_t status;
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		status = os_counter_increment(counter_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_INCREMENTCOUNTER;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_counter_type = counter_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_IncrementCounter, status, 1, (uintptr_t)counter_id);
	return (StatusType)status;
}

#endif

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
