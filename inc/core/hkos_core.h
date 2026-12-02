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

#ifndef HKOS_CORE_H
#define HKOS_CORE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Including File */
#include <nuttx/config.h>
#include "hkos_types.h"
#include "hkos_core_internal.h"

/* Get Core Configuration Information Handler according ID */
#define OS_CORE_CFG_GET(_id) (os_core_cfg_ref_table[_id])

/*! Core declare*/
#define DeclareCore(section_const, section_var, core_id)                         \
	HKOS_LINK_ENTRY_DECLARE(section_var, os_obj, os_core_inst_t, core_id);         \
	HKOS_LINK_ENTRY_DECLARE(section_const, os_core, const os_core_cfg_t, core_id)

#define OSCORECFGVAR(core_id) HKOS_LINK_ENTRY_NAME(os_core, core_id)

#define OSCOREOBJVAR(core_id) HKOS_LINK_ENTRY_NAME(os_obj, core_id)

#define OS_START_SEC_CODE
#include "hkos_memmap.h"

/*!  \brief          Core bring-up barriers
 *  \details        A barrier is a rendezvous: each core sets its bit in the stage's
 *                  mask and then waits until every core has arrived. Which stage a
 *                  call belongs to is the argument, not the function name, so a
 *                  third stage costs one enumerator instead of a new service and a
 *                  new flag word.
 *
 *  \param[in]      phase  barrier stage; must be a member of the enumeration
 *
 *  \return         None
 *
 *  \context        KERNEL
 *  \reentrant      FALSE
 *  \synchronous    TRUE
 */
typedef enum {
	OS_CORE_BARRIER_BRINGUP = 0, /*!< per-core subsystems are up, nothing scheduled yet */
	OS_CORE_BARRIER_ONLINE,      /*!< every core has completed bring-up */
	OS_CORE_BARRIER_COUNT        /*!< number of stages; not a valid argument */
} os_core_barrier_phase_t;

#if (CONFIG_RT_FRAMEWORK_NCORES > 1)
FUNC(void, OS_CODE) os_core_barrier_enter(os_core_barrier_phase_t phase);
#else
#define os_core_barrier_enter(phase) ((void)(phase))
#endif

/*!  \brief         下电时核间同步
 *  \details        None
 *
 *  \param[in]      None
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \context        KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
#if (CONFIG_RT_FRAMEWORK_NCORES > 1)
FUNC(void, OS_CODE) os_core_shutdown_sync(void);
#else
#define os_core_shutdown_sync()
#endif

/*!  \brief         After this service the OS on all AUTOSAR cores is shut down. Allowed at TASK level and ISR level
 *                  and also internally by the OS. The function will never return. The function will force other cores
 *                  into a shutdown.
 *  \details        None
 *
 *  \param[in]      None
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \context        ANY|TASK|ISR1|ISR2|KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
FUNC(void, OS_CODE) os_shutdown_all_cores(StatusType error_status);

/*!  \brief         Shut down the specific core.
 *  \details        None
 *
 *  \param[in]      error_status: The error status
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \context        ANY|TASK|ISR1|ISR2|KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
FUNC(void, OS_CODE) os_shutdown_core(StatusType error_status);

/*!  \brief         Shut down the os.
 *  \details        None
 *
 *  \param[in]      error_status: The error status
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \context        ANY|TASK|ISR1|ISR2|KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
FUNC(void, OS_CODE) os_shutdown_os(StatusType error_status);

#define OS_STOP_SEC_CODE
#include "hkos_memmap.h"

#ifdef __cplusplus
}
#endif

#endif /* HKOS_CORE_H */
