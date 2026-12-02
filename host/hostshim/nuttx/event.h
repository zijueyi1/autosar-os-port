/*
 * Parse-only stand-in for <nuttx/event.h>.
 * Copyright 2026 Evan Yi; Apache-2.0 (see LICENSE).
 *
 * The framework headers name one type from this header. No event
 * behaviour is provided and none may be: the host units in this repository
 * verify data structures, and a fake event subsystem would be a second
 * implementation pretending to be NuttX.
 */

#ifndef __HOSTSHIM_NUTTX_EVENT_H
#define __HOSTSHIM_NUTTX_EVENT_H

#include <stdint.h>

typedef uint32_t nxevent_mask_t;

#endif /* __HOSTSHIM_NUTTX_EVENT_H */
