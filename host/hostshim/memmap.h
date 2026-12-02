/*
 * The do-nothing default for the AUTOSAR memory-section mechanism.
 * Copyright 2026 Evan Yi; Apache-2.0 (see LICENSE).
 *
 * Every AUTOSAR translation unit brackets its code with
 *
 *     #define OS_START_SEC_CODE
 *     #include "memmap.h"
 *     ...
 *     #define OS_STOP_SEC_CODE
 *     #include "memmap.h"
 *
 * and memmap.h belongs to the *project*, not to the component: it is where a
 * project decides which linker section a named section maps to. An empty
 * memmap.h is a legal project configuration (everything lands in the default
 * sections), so this file is a legal memmap.h rather than an imitation of one.
 * The GENERATED memmap.h that the framework's build normally uses is not in this
 * repository and is not reproducible here.
 */

#ifndef __HOSTSHIM_MEMMAP_H
#define __HOSTSHIM_MEMMAP_H

/* Intentionally empty: the section macros are defined by the including file. */

#endif /* __HOSTSHIM_MEMMAP_H */
