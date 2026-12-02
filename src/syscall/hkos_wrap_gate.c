/*
 * The syscall gate and the error-reporting entry point.
 *
 * One of five units holding the public API syscall wrappers; this one holds
 * the gate decision and error-reporting entry point. This file answers one
 * question for every service in the other files: does this call have to cross
 * into privileged mode, or can it run in place? The two conditions that answer
 * it are in syscall_is_required(), and they are the reason the answer depends on
 * the MPU set as well as on the privilege mode.
 *
 * service_error_report() lives here because it is the one service that reports on
 * the others: it takes the same gate decision and forwards an argument list.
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

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
bool syscall_is_required(void)
{
	if (up_is_privilege_mode() == FALSE) {
		return TRUE;
	}

#if defined(CONFIG_RT_FRAMEWORK_MEMORY_PROTECTION) && (CONFIG_RT_FRAMEWORK_MEMORY_PROTECTION == 1)
	if (up_get_mpu_set() != 0U) {
		return TRUE;
	}
#endif

	return FALSE;
}
#endif

#define OS_START_SEC_CODE
#include "hkos_memmap.h"

#if defined(CONFIG_RT_FRAMEWORK_ERROR) && (CONFIG_RT_FRAMEWORK_ERROR == 1)
FUNC(void, OS_CODE) service_error_report(OSServiceIdType service_id, os_status_t error_status, uint32 param_cnt, ...)
{
	va_list args;

	va_start(args, param_cnt);

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		vservice_error_report(service_id, error_status, param_cnt, args);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SERVICEERRORREPORT;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_service_id = service_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_os_status = error_status;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_3].param_uint32_t = param_cnt;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_4].param_va_list = args;
		up_syscall(&syscall);
	}
#endif
	va_end(args);
}
#endif

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
