/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * Checks for the real OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR macro in
 * inc/sched/hkos_schedtable.h over the real os_schedtable_cfg_t layout.
 * Pins both the recovery invariant and the copied-member hazard.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "hk_check.h"
#include "hk_container.h"

/* Scoped portability macros for direct inclusion of inc/sched/hkos_schedtable.h:
 *  - register_t collides with Darwin/BSD system types reached via <stdio.h>;
 *  - FUNC() comes from target Compiler.h, which stays absent from host/hostshim/
 *    so prototype qualifiers collapse to plain C declarations in this TU only.
 */
#define register_t hkos_register_t
#define FUNC(rettype, memclass) rettype
#include "hkos_schedtable.h"
#undef FUNC
#undef register_t

static void noop_callback(struct hrtimer_s *hrtimer)
{
	(void)hrtimer;
}

int hk_container_selftest(void)
{
	os_schedtable_inst_t inst;
	os_schedtable_inst_t other_inst;
	os_schedtable_cfg_t cfg = {
		.instance = &inst,
		.schedtable_name = "sched_primary",
		.expire_point_list = NULL,
		.action_config = {
			.hrtimer = &inst.hrtimer,
			.counter = NULL,
			.action_callback = noop_callback,
		},
		.autostart = {
			.autostart_mode = 0U,
			.type = SCHTBL_AUTOSTART_RELATIVE,
			.offset = 0U,
		},
		.duration = 1000U,
		.expiry_point_cnt = 4U,
		.precision = 0U,
		.access_app_mask = 1U,
		.schedtable_id = 7U,
		.repeating = SCHTBL_REPEATING,
		.sync_strategy = NONE,
		.app_owner_id = 0U,
	};
	os_schedtable_cfg_t other = {
		.instance = &other_inst,
		.schedtable_name = "sched_secondary",
		.expire_point_list = NULL,
		.action_config = {
			.hrtimer = &other_inst.hrtimer,
			.counter = NULL,
			.action_callback = noop_callback,
		},
		.autostart = {
			.autostart_mode = 0U,
			.type = SCHTBL_AUTOSTART_ABSOLUTE,
			.offset = 10U,
		},
		.duration = 2000U,
		.expiry_point_cnt = 2U,
		.precision = 5U,
		.access_app_mask = 2U,
		.schedtable_id = 8U,
		.repeating = SCHTBL_SINGLE_SHOT,
		.sync_strategy = EXPLICIT,
		.app_owner_id = 1U,
	};
	const os_schedtable_cfg_t *recovered;
	const os_schedtable_cfg_t *recovered_other;
	os_action_cfg_t copy;

	(void)memset(&inst, 0, sizeof(inst));
	(void)memset(&other_inst, 0, sizeof(other_inst));

	hk_check_reset();

	/* 1. Real macro recovery returns the enclosing os_schedtable_cfg_t object. */
	recovered = OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR(&cfg.action_config);
	HK_CHECK(recovered == &cfg);
	if (recovered == &cfg) {
		HK_CHECK(recovered->duration == 1000U);
		HK_CHECK(recovered->expiry_point_cnt == 4U);
		HK_CHECK(recovered->schedtable_id == 7U);
		HK_CHECK(recovered->instance == &inst);
		HK_CHECK(recovered->action_config.action_callback == noop_callback);
	}

	/* 2. The embedded member offset is non-zero and invariant across instances. */
	HK_CHECK(offsetof(os_schedtable_cfg_t, action_config) > 0U);
	HK_CHECK(offsetof(os_schedtable_cfg_t, action_config) ==
		 (size_t)((const uint8_t *)&cfg.action_config - (const uint8_t *)&cfg));
	recovered_other = OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR(&other.action_config);
	HK_CHECK(recovered_other == &other);
	if (recovered_other == &other) {
		HK_CHECK(recovered_other->schedtable_id == 8U);
	}

	/* 3. Real macro agrees with generic container recovery. */
	HK_CHECK(HK_CONTAINER_OF(&cfg.action_config, os_schedtable_cfg_t, action_config) == &cfg);
	HK_CHECK(HK_CONTAINER_OF(&cfg.action_config, os_schedtable_cfg_t, action_config) == recovered);

	/* 4. The hazard: a copied action record is not inside any schedule table,
	 * so recovery from it points outside both configuration structures. */
	copy = cfg.action_config;
	HK_CHECK(OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR(&copy) != &cfg);
	HK_CHECK(OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR(&copy) != &other);

	return hk_check_failures();
}
