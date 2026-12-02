/*
 * Host stand-in for <nuttx/config.h>.
 *
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * This file is NOT NuttX and does not implement any NuttX behaviour. It exists
 * so that the portable units under host/ can be compiled outside a NuttX tree:
 * the framework's headers read a handful of CONFIG_* symbols and nothing else.
 *
 * Only the switches actually consumed by the extracted units are defined here,
 * with the framework's feature defaults. Adding a symbol here has exactly one
 * meaning: "a host unit reads it". Anything else belongs in a real NuttX
 * configuration, which this repository does not have.
 */

#ifndef __HOSTSHIM_NUTTX_CONFIG_H
#define __HOSTSHIM_NUTTX_CONFIG_H

/* Framework feature switches (RT_FRAMEWORK_*). */
#define CONFIG_RT_FRAMEWORK 1
#define CONFIG_RT_FRAMEWORK_ERROR 1
#define CONFIG_RT_FRAMEWORK_EXTENDED_STATUS 1
#define CONFIG_RT_FRAMEWORK_ACCESSCHECK 1
#define CONFIG_RT_FRAMEWORK_MULTIAPP 1
#define CONFIG_RT_FRAMEWORK_SCHTBL 1
#define CONFIG_RT_FRAMEWORK_SPINLOCK 1
#define CONFIG_RT_FRAMEWORK_COUNTER 1
#define CONFIG_RT_FRAMEWORK_SYSCALL 1
#define CONFIG_RT_FRAMEWORK_IOC 1
#define CONFIG_RT_FRAMEWORK_IPICALL 1
#define CONFIG_RT_FRAMEWORK_MEMPOOL 1
#define CONFIG_RT_FRAMEWORK_HOOK 1
#define CONFIG_RT_FRAMEWORK_ISOLATE 1
#define CONFIG_RT_FRAMEWORK_MEMORY_PROTECTION 1
#define CONFIG_RT_FRAMEWORK_HAVE_TRAP_HANDLER 1

/* The SMP default is the NuttX CPU count (BMP_NCPUS); 2 keeps the
 * multi-core code paths of the extracted units visible on the host. */
#define CONFIG_RT_FRAMEWORK_NCORES 2
#define CONFIG_SMP 1

#endif /* __HOSTSHIM_NUTTX_CONFIG_H */
