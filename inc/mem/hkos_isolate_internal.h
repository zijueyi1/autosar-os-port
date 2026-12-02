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
#ifndef HKOS_ISOLATE_INTERNAL_H
#define HKOS_ISOLATE_INTERNAL_H

#include <nuttx/config.h>
#include "hkos_application.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ISOLATE_PPC_FLAG_CALL_ENTER       (0u)
#define ISOLATE_PPC_FLAG_CALL_EXIT        (1u)

struct os_isolate_ppc_context_s {
	const struct mpu_access_right_s *access_right;
	const struct mpu_access_right_s *target_access_right;

	const struct os_app_cfg_s *app_cfg;

	boolean is_privilege;
	boolean target_is_privilege;

	uint8 set_num;
	uint8 target_set_num;

};

/* Protected-function ownership table: one row per protected function, one column
 * per core, so that the same protected function can belong to different
 * OS-Applications on different cores.
 *
 * INTEGRATION REQUIREMENT: the configuration generator emits this table under a
 * different default symbol; an integration must emit or alias the generated
 * artefact as hkos_prot_owner_table. */
extern const uint8 *const hkos_prot_owner_table[];

/*!  \brief          Owner of a protected function on a given core
 *  \details        The protection table is two-dimensional on purpose: the same
 *                  protected function may belong to different OS-Applications on
 *                  different cores, which a one-dimensional table cannot express.
 *                  The lookup is a named function rather than an inline index
 *                  expression so that this dimension has exactly one place to be
 *                  read, documented and changed.
 *
 *  \param[in]      func_id  protected function identifier
 *  \param[in]      core_id  core whose ownership record is requested
 *
 *  \return         OS-Application that owns the function on that core
 *
 *  \context        KERNEL
 */
FUNC(ApplicationType, OS_CODE) isolate_owner_of_func_on_core(uint32_t func_id, CoreIdType core_id);

#ifdef __cplusplus
}
#endif

#endif /*  HKOS_ISOLATE_INTERNAL_H */
