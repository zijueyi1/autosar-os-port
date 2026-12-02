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

#ifndef HKOS_ISR_H
#define HKOS_ISR_H

#ifdef __cplusplus
extern "C" {
#endif

/* Including File */
#include <nuttx/config.h>
#include "hkos_types.h"
#include "hkos_isr_internal.h"
#include "hkos_context_internal.h"

#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP== 1)
#include "hkos_application.h"
#endif

#include "hkos_task.h"

/* Global Macro Definition */

/*! 声明ISR */
#define DeclareISR(section_const, section_var, core, isr)                                 \
	HKOS_LINK_ENTRY_DECLARE(section_var, os_obj, os_isr_inst_t, core##isr);                 \
	HKOS_LINK_ENTRY_DECLARE(section_const, os_isr, const os_isr_cfg_t, core##isr)
#define DeclareCounterISR(section_const, section_var, core, isr)                          \
	HKOS_LINK_ENTRY_DECLARE(section_var, os_obj, os_isr_inst_t, core##isr);                 \
	HKOS_LINK_ENTRY_DECLARE(section_const, os_isr, const os_counter_isr_cfg_t, core##isr)

#define ISRCFGVAR(core, isr) HKOS_LINK_ENTRY_NAME(os_isr, core##isr)
#define ISROBJVAR(core, isr) HKOS_LINK_ENTRY_NAME(os_obj, core##isr)

#ifdef __cplusplus
}
#endif

#endif /* HKOS_ISR_H */
