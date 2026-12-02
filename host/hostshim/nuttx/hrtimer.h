/*
 * Parse-only stand-in for <nuttx/hrtimer.h>.
 * Copyright 2026 Evan Yi; Apache-2.0 (see LICENSE).
 *
 * Type names only. The framework headers take `struct hrtimer_s`,
 * `struct hrtimer_queue_s`, `hrtimer_tick_t`, and `hrtimer_callback_t` from
 * NuttX's hrtimer header; the timer functions (hrtimer_init and friends) are
 * deliberately absent so no NuttX timer subsystem is simulated on host.
 */

#ifndef __HOSTSHIM_NUTTX_HRTIMER_H
#define __HOSTSHIM_NUTTX_HRTIMER_H

#include <stdint.h>

typedef uint64_t hrtimer_tick_t;

struct hrtimer_s;
struct hrtimer_queue_s {
	uint32_t reserved;
};

typedef void (*hrtimer_callback_t)(struct hrtimer_s *hrtimer);

struct hrtimer_s {
	struct hrtimer_queue_s *queue;
	hrtimer_callback_t callback;
	void *arg;
};

#endif /* __HOSTSHIM_NUTTX_HRTIMER_H */
