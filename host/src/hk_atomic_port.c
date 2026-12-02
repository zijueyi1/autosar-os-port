/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * C11 implementation of the atomic contract declared in hk_atomic.h. Every
 * operation is sequentially consistent: the framework's uses are
 * read-modify-write on a single word for bring-up masks and spinlock tokens,
 * where the cost of stricter ordering is irrelevant and the cost of a wrong
 * ordering assumption is a hung core.
 */

#include <stdatomic.h>

#include "hk_atomic.h"

/* The public struct is deliberately layout-plain ("volatile uint32_t") so that
 * it can be embedded in framework-shaped configuration structs. The atomic
 * operations reach it through a cast: with C11 a _Atomic uint32_t has the same
 * size and alignment as uint32_t on every target this repository builds for,
 * which is asserted once at compile time below. */
_Static_assert(sizeof(_Atomic uint32_t) == sizeof(uint32_t), "C11 atomic uint32_t changed layout");
_Static_assert(_Alignof(_Atomic uint32_t) == _Alignof(uint32_t), "C11 atomic uint32_t changed alignment");

static inline _Atomic uint32_t *as_atomic(hk_atomic_t *atom)
{
	return ( _Atomic uint32_t *)&atom->value;
}

static inline const _Atomic uint32_t *as_const_atomic(const hk_atomic_t *atom)
{
	return (const _Atomic uint32_t *)&atom->value;
}

void hk_atomic_init(hk_atomic_t *atom, uint32_t value)
{
	atomic_init(as_atomic(atom), value);
}

uint32_t hk_atomic_load(const hk_atomic_t *atom)
{
	return atomic_load(as_const_atomic(atom));
}

void hk_atomic_store(hk_atomic_t *atom, uint32_t value)
{
	atomic_store(as_atomic(atom), value);
}

uint32_t hk_atomic_or(hk_atomic_t *atom, uint32_t mask)
{
	return atomic_fetch_or(as_atomic(atom), mask);
}

uint32_t hk_atomic_and(hk_atomic_t *atom, uint32_t mask)
{
	return atomic_fetch_and(as_atomic(atom), mask);
}

uint32_t hk_atomic_fetch_add(hk_atomic_t *atom, uint32_t increment)
{
	return atomic_fetch_add(as_atomic(atom), increment);
}

bool hk_atomic_cas(hk_atomic_t *atom, uint32_t expect, uint32_t desired)
{
	return atomic_compare_exchange_strong(as_atomic(atom), &expect, desired);
}
