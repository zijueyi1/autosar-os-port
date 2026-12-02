/*
 * Parse-only stand-in for <nuttx/irq.h>.
 * Copyright 2026 Evan Yi; Apache-2.0 (see LICENSE).
 *
 * Type names only. The framework headers take `irqlevel_t` from NuttX's
 * interrupt header; the interrupt *functions* (enter_critical_section and
 * friends) are deliberately absent, because a host stub that pretends to
 * implement interrupt masking would be a second, silently different
 * implementation of the thing under test.
 */

#ifndef __HOSTSHIM_NUTTX_IRQ_H
#define __HOSTSHIM_NUTTX_IRQ_H

#include <stdint.h>

typedef uint32_t irqstate_t;
typedef uint8_t irqlevel_t;

#endif /* __HOSTSHIM_NUTTX_IRQ_H */
