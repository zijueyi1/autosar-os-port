# Host build matrix: what compiles here, what does not, and what each blocked file needs

Generated from the tree by `tools/build_matrix.py` (run it to refresh), not written
by hand. Two questions are answered separately, because they have different
answers:

1. **Can a framework translation unit be compiled on this host?** 0 of 29 can.
2. **Can a framework header be parsed on this host?** 24 of 66 can, and the other
   42 each name exactly what they are missing.

## Host-compilable units in this repository

Seven host-side test suites exercising portable units, direct assertions against
three framework headers, shared pure-C11 helpers, and the self-test harness:

| Unit | Header | What it verifies |
|---|---|---|
| list | `inc/hkos_list.h` directly (no host copy) | intrusive last-pointer list: append, insert, remove, entry recovery, drain |
| upstream | `inc/hkos_types.h` directly | packed status-code macros (`OS_STATUS_TYPE_CONVERSION`, `OS_STATUS_*`) and width alignment |
| status | `host/include/hk_status.h` + `inc/hkos_types.h` | status-code packing/decoding, no collisions across 648 (base, variant) pairs, and base-mask overflow protection |
| atomic | `host/include/hk_atomic.h` | C11 read-modify-write port; 4 threads x 20,000 CAS increments, plus CPU-mask helpers |
| container | `inc/sched/hkos_schedtable.h` directly | `OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR` over real `os_schedtable_cfg_t`, cross-checked with `HK_CONTAINER_OF` and the copied-member hazard |
| arith | `inc/hkos_arith.h` directly | pure C11 counter wraparound, schedule-table deviation/offset/sync/mask, saturating counter, and mempool block/freelist validation |
| mempool | `inc/hkos_mempool_core.h` directly | pure C11 lock-free pool init, aligned alloc, watermark/failure tracking, bounds-checked free, cross-pool rejection, and double-free rejection |

The list, status, container, arithmetic, and mempool checks include the
framework headers directly. There is no second copy of those implementations in
this repository; the decision and its reasoning are in `docs/BUILD-NOTES.md`
("one copy rule").

## The shim surface, and where it stops

| Shim | Provides | Refuses to provide |
|---|---|---|
| `host/hostshim/nuttx/config.h` | the `CONFIG_*` switches a host unit reads | anything else; a symbol may be added only when a unit reads it |
| `host/hostshim/Os_Types.h` | base type names, OSEK base codes, `ScheduleTableStatus` tag, parse-placeholder extended codes | authoritative extended status values, any function |
| `host/hostshim/nuttx/{event,sched,irq,hrtimer}.h` | parse-only type names (`nxevent_mask_t`, `irqlevel_t`, `struct hrtimer_s`, `struct hrtimer_queue_s`, `hrtimer_tick_t`, `hrtimer_callback_t`) | NuttX functions, timer queues, interrupt masking, scheduler behaviour |
| `host/hostshim/memmap.h` | the do-nothing default for AUTOSAR sections — a legal project configuration | the generated memmap.h |
| *(absent by choice)* `Compiler.h` | — | `Os_AtomicOr`/`Os_AtomicAnd`, `FUNC`, `inline_function`; that contract is written down and implemented in `host/include/hk_atomic.h` instead |

22 of the 42 blocked headers are blocked by `Compiler.h` alone. That is the boundary:
the type shims above supply *names*, while `Compiler.h` would supply *semantics*, and
a second semantic implementation of the atomic and section conventions is what
this project avoids shipping.

## Why this table is a deliverable rather than an apology

The framework cannot be built here for reasons that are countable, and each count
names a specific file. The alternative — growing the shims until a wider compile
"works" — would produce a build that proves nothing about the framework while
looking like proof. The line held here is: type names, feature switches, pure
C11 helpers (`inc/hkos_arith.h`, `inc/hkos_mempool_core.h`), and the standard
`memmap.h` default are fair game; NuttX behaviour, generated configuration tables,
and the target compiler abstraction are not.

## Generated tables

### Framework sources

| Source | Parses on host | First blocker | External headers | `CONFIG_*` beyond the shim |
|---|---|---|---|---|
| `src/core/hkos_application.c` | no | `'Compiler.h' file not found` | `nuttx/config.h` | — |
| `src/core/hkos_core.c` | no | `'Compiler.h' file not found` | `core_cfg.h`, `nuttx/config.h` | `CONFIG_RT_FRAMEWORK_SHUTDOWN_HOOK` |
| `src/core/hkos_error.c` | no | `'Compiler.h' file not found` | `nuttx/config.h` | `CONFIG_RT_FRAMEWORK_ERROR_HOOK`, `CONFIG_RT_FRAMEWORK_PANIC_HOOK`, `CONFIG_RT_FRAMEWORK_PROTECTION_HOOK` |
| `src/core/hkos_hook.c` | no | `'sched/sched.h' file not found` | `nuttx/config.h`, `nuttx/irq.h`, `nuttx/nuttx.h`, `sched/sched.h`, `task/task.h` | `CONFIG_RT_FRAMEWORK_ERROR_HOOK`, `CONFIG_RT_FRAMEWORK_POSTTASK_HOOK`, `CONFIG_RT_FRAMEWORK_PRETASK_HOOK`, `CONFIG_RT_FRAMEWORK_PROTECTION_HOOK`, `CONFIG_RT_FRAMEWORK_SHARE_HOOK_STACK`, `CONFIG_RT_FRAMEWORK_SHUTDOWN_HOOK`, `CONFIG_RT_FRAMEWORK_STARTUP_HOOK` |
| `src/core/hkos_startup.c` | no | `'Compiler.h' file not found` | `nuttx/config.h` | `CONFIG_RT_FRAMEWORK_RESOURCE` |
| `src/ipc/hkos_ioc.c` | no | `unknown type name 'IocIdType'; did you mean 'CoreIdType'?` | `application_cfg.h`, `nuttx/config.h` | `CONFIG_RT_FRAMEWORK_RESOURCE` |
| `src/ipc/hkos_ipicall.c` | no | `'nuttx/spinlock.h' file not found` | `application_cfg.h`, `nuttx/config.h`, `nuttx/spinlock.h` | `CONFIG_RT_FRAMEWORK_IPICALL_SYNC`, `CONFIG_RT_FRAMEWORK_IPICALL_TEST` |
| `src/mem/hkos_isolate.c` | no | `'Compiler.h' file not found` | `application_cfg.h`, `isolate_ppc_cfg.h`, `nuttx/config.h`, `nuttx/irq.h` | — |
| `src/mem/hkos_mempool.c` | no | `'Os.h' file not found` | `Os.h`, `application_cfg.h`, `core_cfg.h`, `mempool_cfg.h`, `nuttx/config.h` | — |
| `src/sched/hkos_counter.c` | no | `type specifier missing, defaults to 'int'; ISO C99 and later do not su` | `counter_cfg.h`, `nuttx/config.h` | — |
| `src/sched/hkos_interrupt.c` | no | `'nuttx/arch.h' file not found` | `isr_cfg.h`, `nuttx/arch.h`, `nuttx/config.h` | `CONFIG_RT_FRAMEWORK_CAT1_INT_LEVEL_CONTROL`, `CONFIG_RT_FRAMEWORK_CAT2_INT_LEVEL_CONTROL`, `CONFIG_RT_FRAMEWORK_MAX_CAT1_INT_LEVEL`, `CONFIG_RT_FRAMEWORK_MAX_CAT2_INT_LEVEL` |
| `src/sched/hkos_isr.c` | no | `'Compiler.h' file not found` | `arch/irq_dispatch.h`, `nuttx/config.h`, `sched/sched.h` | `CONFIG_ARCH_HAVE_IRQ_PRIO_MASK_CONTEXT`, `CONFIG_ARCH_IRQ_NESTING_LIMIT`, `CONFIG_IRQ_USE_ARCH_DISPATCH`, `CONFIG_RT_FRAMEWORK_CAT0_INT_IS_IRQ`, `CONFIG_RT_FRAMEWORK_INT_LEVEL`, `CONFIG_STACK_OVERFLOW_CHECK` |
| `src/sched/hkos_schedtable_boot.c` | no | `type specifier missing, defaults to 'int'; ISO C99 and later do not su` | `application_cfg.h`, `core_cfg.h`, `nuttx/config.h`, `schedtable_cfg.h` | — |
| `src/sched/hkos_schedtable_chain.c` | no | `type specifier missing, defaults to 'int'; ISO C99 and later do not su` | `application_cfg.h`, `core_cfg.h`, `nuttx/config.h`, `schedtable_cfg.h` | — |
| `src/sched/hkos_schedtable_ctrl.c` | no | `type specifier missing, defaults to 'int'; ISO C99 and later do not su` | `application_cfg.h`, `core_cfg.h`, `nuttx/config.h`, `schedtable_cfg.h` | — |
| `src/sched/hkos_schedtable_lookup.c` | no | `type specifier missing, defaults to 'int'; ISO C99 and later do not su` | `application_cfg.h`, `core_cfg.h`, `nuttx/config.h`, `schedtable_cfg.h` | — |
| `src/sched/hkos_schedtable_sync.c` | no | `type specifier missing, defaults to 'int'; ISO C99 and later do not su` | `application_cfg.h`, `core_cfg.h`, `nuttx/config.h`, `schedtable_cfg.h` | — |
| `src/sched/hkos_task.c` | no | `'nuttx/signal.h' file not found` | `nuttx/config.h`, `nuttx/event.h`, `nuttx/sched_note.h`, `nuttx/signal.h`, `sched/sched.h` | `CONFIG_RT_FRAMEWORK_RESOURCE`, `CONFIG_RT_FRAMEWORK_SHARE_TASK_STACK`, `CONFIG_RT_FRAMEWORK_TASK_MULTIPLE_ACTIVATION`, `CONFIG_SCHED_INSTRUMENTATION` |
| `src/sched/hkos_thread.c` | no | `'nuttx/signal.h' file not found` | `nuttx/config.h`, `nuttx/irq.h`, `nuttx/sched_note.h`, `nuttx/signal.h`, `sched/sched.h`, `task/task.h` | `CONFIG_RT_FRAMEWORK_SHARE_HOOK_STACK` |
| `src/sync/hkos_event.c` | no | `unknown type name 'irqlevel_t'` | `nuttx/config.h`, `nuttx/event.h`, `nuttx/sched.h` | — |
| `src/sync/hkos_resource.c` | no | `'Os.h' file not found` | `Os.h`, `sched.h` | — |
| `src/sync/hkos_spinlock.c` | no | `typedef redefinition with different types ('uintptr_t' (aka 'unsigned ` | `nuttx/config.h` | — |
| `src/syscall/hkos_syscall.c` | no | `unknown type name 'IocIdType'; did you mean 'CoreIdType'?` | `application_cfg.h`, `nuttx/irq.h` | `CONFIG_RT_FRAMEWORK_RESOURCE` |
| `src/syscall/hkos_wrap_gate.c` | no | `'Os.h' file not found` | `Os.h`, `application_cfg.h`, `nuttx/config.h`, `nuttx/irq.h` | `CONFIG_RT_FRAMEWORK_RESOURCE` |
| `src/syscall/hkos_wrap_ioc.c` | no | `'Os.h' file not found` | `Os.h`, `application_cfg.h`, `nuttx/config.h`, `nuttx/irq.h` | `CONFIG_RT_FRAMEWORK_RESOURCE` |
| `src/syscall/hkos_wrap_sched.c` | no | `'Os.h' file not found` | `Os.h`, `application_cfg.h`, `nuttx/config.h`, `nuttx/irq.h` | `CONFIG_RT_FRAMEWORK_RESOURCE` |
| `src/syscall/hkos_wrap_sync.c` | no | `'Os.h' file not found` | `Os.h`, `application_cfg.h`, `nuttx/config.h`, `nuttx/irq.h` | `CONFIG_RT_FRAMEWORK_RESOURCE` |
| `src/syscall/hkos_wrap_task.c` | no | `'Os.h' file not found` | `Os.h`, `application_cfg.h`, `nuttx/config.h`, `nuttx/irq.h` | `CONFIG_RT_FRAMEWORK_RESOURCE` |
| `src/trap/hkos_trap.c` | no | `'Compiler.h' file not found` | `nuttx/config.h` | — |

**0 of 29 framework sources parse; 29 blocked.**

### Framework headers

Parse OK (24): `hkos_application_types.h`, `hkos_context_types.h`, `hkos_core_types.h`, `hkos_hook_types.h`, `hkos_arith.h`, `hkos_list.h`, `hkos_memmap.h`, `hkos_mempool_core.h`, `hkos_types.h`, `hkos_ioc_types.h`, `hkos_mempool_types.h`, `hkos_counter_internal.h`, `hkos_counter_types.h`, `hkos_isr_types.h`, `hkos_schedtable_types.h`, `hkos_task_types.h`, `hkos_thread_types.h`, `hkos_lock_internal.h`, `hkos_lock_types.h`, `hkos_resource_types.h`, `hkos_spinlock_types.h`, `hkos_syscall_types.h`, `hkos_wrap_internal.h`, `hkos_trap_types.h`

### Blocker census for the 42 headers that do not parse

| Missing dependency | Headers blocked |
|---|---|
| `'Compiler.h' file not found` | 22 |
| `type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]` | 4 |
| `unknown type name 'IocIdType'; did you mean 'CoreIdType'?` | 3 |
| `unknown type name 'irqlevel_t'` | 3 |
| `'mempool_lcfg.h' file not found` | 2 |
| `'hkos_compiler_cfg.h' file not found` | 2 |
| `'arch/trap.h' file not found` | 2 |
| `unknown type name 'inline_function'` | 1 |
| `unknown type name 'uint8'` | 1 |
| `field has incomplete type 'struct hrtimer_s'` | 1 |
| `'nuttx/compiler.h' file not found` | 1 |

### Per-header detail

| Header | First blocker |
|---|---|
| `inc/core/hkos_application.h` | `'Compiler.h' file not found` |
| `inc/core/hkos_application_internal.h` | `'Compiler.h' file not found` |
| `inc/core/hkos_context.h` | `'Compiler.h' file not found` |
| `inc/core/hkos_context_internal.h` | `'Compiler.h' file not found` |
| `inc/core/hkos_core.h` | `'Compiler.h' file not found` |
| `inc/core/hkos_core_internal.h` | `'Compiler.h' file not found` |
| `inc/core/hkos_cpuset.h` | `'Compiler.h' file not found` |
| `inc/core/hkos_cpuset_internal.h` | `'Compiler.h' file not found` |
| `inc/core/hkos_error.h` | `unknown type name 'inline_function'` |
| `inc/core/hkos_error_internal.h` | `'Compiler.h' file not found` |
| `inc/core/hkos_hook.h` | `'Compiler.h' file not found` |
| `inc/core/hkos_hook_internal.h` | `'Compiler.h' file not found` |
| `inc/hkos_atomic.h` | `'Compiler.h' file not found` |
| `inc/ipc/hkos_ioc.h` | `unknown type name 'IocIdType'; did you mean 'CoreIdType'?` |
| `inc/ipc/hkos_ioc_internal.h` | `unknown type name 'IocIdType'; did you mean 'CoreIdType'?` |
| `inc/ipc/hkos_ipicall.h` | `'Compiler.h' file not found` |
| `inc/ipc/hkos_ipicall_internal.h` | `'Compiler.h' file not found` |
| `inc/ipc/hkos_ipicall_types.h` | `unknown type name 'uint8'` |
| `inc/mem/hkos_isolate.h` | `'Compiler.h' file not found` |
| `inc/mem/hkos_isolate_internal.h` | `'Compiler.h' file not found` |
| `inc/mem/hkos_mempool.h` | `'mempool_lcfg.h' file not found` |
| `inc/mem/hkos_mempool_internal.h` | `'mempool_lcfg.h' file not found` |
| `inc/sched/hkos_counter.h` | `type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]` |
| `inc/sched/hkos_interrupt.h` | `unknown type name 'irqlevel_t'` |
| `inc/sched/hkos_interrupt_internal.h` | `unknown type name 'irqlevel_t'` |
| `inc/sched/hkos_interrupt_types.h` | `unknown type name 'irqlevel_t'` |
| `inc/sched/hkos_isr.h` | `'Compiler.h' file not found` |
| `inc/sched/hkos_isr_internal.h` | `'Compiler.h' file not found` |
| `inc/sched/hkos_schedtable.h` | `type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]` |
| `inc/sched/hkos_schedtable_internal.h` | `field has incomplete type 'struct hrtimer_s'` |
| `inc/sched/hkos_task.h` | `'Compiler.h' file not found` |
| `inc/sched/hkos_task_internal.h` | `'Compiler.h' file not found` |
| `inc/sched/hkos_thread_internal.h` | `'nuttx/compiler.h' file not found` |
| `inc/sync/hkos_event.h` | `type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]` |
| `inc/sync/hkos_event_internal.h` | `type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]` |
| `inc/sync/hkos_resource.h` | `'hkos_compiler_cfg.h' file not found` |
| `inc/sync/hkos_resource_internal.h` | `'hkos_compiler_cfg.h' file not found` |
| `inc/sync/hkos_spinlock.h` | `'Compiler.h' file not found` |
| `inc/sync/hkos_spinlock_internal.h` | `'Compiler.h' file not found` |
| `inc/syscall/hkos_syscall_internal.h` | `unknown type name 'IocIdType'; did you mean 'CoreIdType'?` |
| `inc/trap/hkos_trap.h` | `'arch/trap.h' file not found` |
| `inc/trap/hkos_trap_internal.h` | `'arch/trap.h' file not found` |
