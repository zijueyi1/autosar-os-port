/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * The smallest possible assertion harness: one counter, one macro, no
 * dependency. Shared by every host unit so a failure prints file:line and
 * expression, and the process exit code is the total failure count.
 */

#ifndef HK_CHECK_H
#define HK_CHECK_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

void hk_check_reset(void);

int hk_check_failures(void);

void hk_check_record_failure(const char *file, int line, const char *expr);

#define HK_CHECK(cond)                                                                                                 \
	do {                                                                                                           \
		if (!(cond)) {                                                                                         \
			hk_check_record_failure(__FILE__, __LINE__, #cond);                                            \
		}                                                                                                      \
	} while (0)

#ifdef __cplusplus
}
#endif

#endif /* HK_CHECK_H */
