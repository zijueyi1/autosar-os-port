/*
 * Parse-only stand-in for <nuttx/sched.h>.
 * Copyright 2026 Evan Yi; Apache-2.0 (see LICENSE).
 *
 * hkos_types.h includes this header; the type it takes from NuttX's scheduler
 * (<nuttx/event.h>) lives in event.h here. Nothing else is provided, because
 * nothing else is parsed by a host unit.
 */

#ifndef __HOSTSHIM_NUTTX_SCHED_H
#define __HOSTSHIM_NUTTX_SCHED_H

#include "nuttx/event.h"

#endif /* __HOSTSHIM_NUTTX_SCHED_H */
