/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 */

#include "hk_check.h"

static int g_failures;

void hk_check_reset(void)
{
	g_failures = 0;
}

int hk_check_failures(void)
{
	return g_failures;
}

void hk_check_record_failure(const char *file, int line, const char *expr)
{
	(void)fprintf(stderr, "  FAIL %s:%d: %s\n", file, line, expr);
	g_failures++;
}
