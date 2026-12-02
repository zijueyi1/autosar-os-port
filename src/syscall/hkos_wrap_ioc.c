/*
 * Inter-OS-Application communication services and the shutdown pair.
 *
 * One of five units holding the public API syscall wrappers. IocSend /
 * IocReceive and the queue/read/write variants are the message-passing surface
 * between OS-Applications; ShutdownOS and ShutdownAllCores are here because they
 * are the two services that end the system rather than change a task's state.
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

#if defined(CONFIG_RT_FRAMEWORK_IOC) && (CONFIG_RT_FRAMEWORK_IOC == 1)
FUNC(StatusType, OS_CODE) IocSend(IocIdType ioc_id, void const *data)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		status = os_ioc_send(ioc_id, data);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_IOCSEND;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_ioc_type = ioc_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_const_void_ref_type = data;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_IocSend, status, 2, (uintptr_t)ioc_id, (uintptr_t)data);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) IocReceive(IocIdType ioc_id, void *data)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		status = os_ioc_recv(ioc_id, data);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_IOCRECEIVE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_ioc_type = ioc_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_void_ref_type = data;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_IocReceive, status, 2, (uintptr_t)ioc_id, (uintptr_t)data);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) IocEmptyQueue(IocIdType ioc_id)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		status = os_ioc_empty_queue(ioc_id);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_IOCEMPTYQUEUE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_ioc_type = ioc_id;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_IocEmptyQueue, status, 1, (uintptr_t)ioc_id);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) IocWrite(IocIdType ioc_id, void const *data)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		status = os_ioc_write(ioc_id, data);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_IOCWRITE;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_ioc_type = ioc_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_const_void_ref_type = data;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_IocWrite, status, 2, (uintptr_t)ioc_id, (uintptr_t)data);
	return (StatusType)status;
}

FUNC(StatusType, OS_CODE) IocRead(IocIdType ioc_id, void *data)
{
	os_status_t status;

#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (syscall_is_required() == FALSE) {
#endif
		status = os_ioc_read(ioc_id, data);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_IOCREAD;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_ioc_type = ioc_id;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_2].param_void_ref_type = data;

		up_syscall(&syscall);

		status = syscall.syscall_return_value.return_os_status;
	}
#endif
	REPORT_SERVICE_ERROR(OSServiceId_IocRead, status, 2, (uintptr_t)ioc_id, (uintptr_t)data);
	return (StatusType)status;
}
#endif

FUNC(void, OS_CODE) ShutdownOS(StatusType error_status)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		os_shutdown_os(error_status);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SHUTDOWNOS;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_error_status = error_status;

		up_syscall(&syscall);
	}
#endif
}

FUNC(void, OS_CODE) ShutdownAllCores(StatusType error_status)
{
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	if (FALSE == syscall_is_required()) {
#endif
		os_shutdown_all_cores(error_status);
#if defined(CONFIG_RT_FRAMEWORK_SYSCALL) && (CONFIG_RT_FRAMEWORK_SYSCALL == 1)
	} else {
		syscall_data_t syscall;

		syscall.syscall_id = OS_SYSCALLID_SHUTDOWNALLCORES;
		syscall.syscall_param[OS_SYSCALLPARAMINDEX_1].param_error_status = error_status;

		up_syscall(&syscall);
	}
#endif
}

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"
