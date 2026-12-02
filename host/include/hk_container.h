/*
 * Copyright (c) 2025 Li Auto Inc. and its affiliates
 * Copyright 2026 Evan Yi
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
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
 *
 * Generic offsetof container recovery helper. The schedule-table container
 * macro itself (OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR) is checked directly from
 * inc/sched/hkos_schedtable.h in host/src/hk_container_check.c.
 */

#ifndef HK_CONTAINER_H
#define HK_CONTAINER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HK_CONTAINER_OF(member_ptr, type, member) ((type *)(void *)((uint8_t *)(member_ptr) - offsetof(type, member)))

#ifdef __cplusplus
}
#endif

#endif /* HK_CONTAINER_H */
