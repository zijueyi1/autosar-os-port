/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * Entry point of the host self-test. Every portable unit lifted out of the
 * framework registers one hk_*_selftest() here; the process exit code is the
 * total number of failed checks, so `ctest` and a shell both understand it.
 */

#include <stdio.h>

#include "hk_check.h"

int hk_list_selftest(void);
int hk_status_selftest(void);
int hk_atomic_selftest(void);
int hk_container_selftest(void);
int hk_upstream_selftest(void);
int hk_arith_selftest(void);
int hk_mempool_selftest(void);

struct hk_selftest_case {
	const char *name;
	int (*run)(void);
};

static const struct hk_selftest_case g_cases[] = {
	{ "list", hk_list_selftest },
	{ "status", hk_status_selftest },
	{ "atomic", hk_atomic_selftest },
	{ "container", hk_container_selftest },
	{ "upstream", hk_upstream_selftest },
	{ "arith", hk_arith_selftest },
	{ "mempool", hk_mempool_selftest },
};

int main(void)
{
	int total = 0;

	for (size_t i = 0; i < (sizeof(g_cases) / sizeof(g_cases[0])); i++) {
		int failures = g_cases[i].run();

		total += failures;
		(void)printf("[%s] %s (%d failure%s)\n", failures == 0 ? "pass" : "FAIL", g_cases[i].name, failures,
			     failures == 1 ? "" : "s");
	}

	(void)printf("host self-test: %zu case(s), %d failure(s)\n", sizeof(g_cases) / sizeof(g_cases[0]), total);
	return total == 0 ? 0 : 1;
}
