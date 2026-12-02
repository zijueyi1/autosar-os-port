# Layering rule

`src/` and `inc/` are grouped by module responsibility, one directory each:

| Directory | Responsibility | Sources | Headers |
|---|---|---|---|
| `core/` | startup, per-core state, error domain, hooks, OS-Applications | `hkos_startup.c`, `hkos_core.c`, `hkos_error.c`, `hkos_hook.c`, `hkos_application.c` | `core`, `context`, `error`, `hook`, `application`, `cpuset` |
| `sched/` | tasks, threads, ISRs, interrupts, counters, schedule tables | `hkos_task.c`, `hkos_thread.c`, `hkos_isr.c`, `hkos_interrupt.c`, `hkos_counter.c`, `hkos_schedtable_{lookup,sync,ctrl,chain,boot}.c` | `task`, `thread`, `isr`, `interrupt`, `counter`, `schedtable` |
| `sync/` | spinlocks, events, resources | `hkos_spinlock.c`, `hkos_event.c`, `hkos_resource.c` | `spinlock`, `lock`, `event`, `resource` |
| `ipc/` | inter-core calls and inter-OS-application communication | `hkos_ipicall.c`, `hkos_ioc.c` | `ipicall`, `ioc` |
| `mem/` | memory pools and the protection/isolation path | `hkos_mempool.c`, `hkos_isolate.c` | `mempool`, `isolate` |
| `syscall/` | privileged service dispatch and the public API surface | `hkos_syscall.c`, `hkos_wrap_{gate,task,sched,sync,ioc}.c` | `syscall`, `wrap` |
| `trap/` | trap handling | `hkos_trap.c` | `trap` |
| `inc/` (root) | cross-module types and pure C11 helpers shared across modules | — | `types`, `list`, `atomic`, `memmap`, `arith`, `mempool_core` |

## Why the layout sits where it does

* `counter` and `schedtable` are in `sched/` because the schedule table is driven
  by a counter action; separating them would put a timer callback in one
  directory and its arming code in another.
* `isolate` is in `mem/` rather than `syscall/`: it owns the protected-function
  ownership table and the privilege/MPU switch, and the syscall path only calls
  into it. Putting it with `syscall` would hide the fact that the memory
  protection path is the reason the syscall layer exists.
* `hkos_wrap_*` lives in `syscall/` because it is the *public* AUTOSAR API
  surface: it is the only unit group that decides whether to run in-process or
  cross the privilege gate.
* `thread` joins `sched/`: a thread is a schedulable entity with its own stack,
  and the task layer refers to it directly.
* `application` joins `core/`: the OS-Application tables are per-core
  configuration, and the startup path fills them.

## Schedule-table and API-surface module split

The schedule-table and syscall-wrapper paths are partitioned along functional seams
rather than kept as two monolithic translation units:

* `hkos_schedtable_*` → **lookup** (definition, id resolution, validity), **sync**
  (global time synchronisation, deviation update and reduction), **ctrl**
  (start/stop/status/async plus the expiry callback), **chain** (chaining and
  application-id masking), **boot** (object construction, the three autostart
  variants, kill).
* `hkos_wrap_*` → **gate** (the single place that decides whether a call crosses),
  **task** (task and event services), **sched** (schedule-table services), **sync**
  (spinlock, interrupt, resource, counter services), **ioc** (IOC plus shutdown).

Helpers needed by more than one file in a split group carry external linkage and
declarations in the module's internal header (eight helpers in
`inc/sched/hkos_schedtable_internal.h`, one in `inc/syscall/hkos_wrap_internal.h`).

## Naming namespaces

| Namespace | Applies to | Namespace role |
|---|---|---|
| `hkos_` | file names, shared pure-C11 helpers (`hkos_arith.h`, `hkos_mempool_core.h`), host-visible tables | module-layer and portability namespace |
| `os_` | internal services of the framework (`os_activate_task`, `os_core_barrier_enter`, ...) | generic OSEK/VDX internal service prefix |
| `HKOS_` | macros, header guards, table/section helpers | module-layer macro and guard prefix |
| `OS_` / `Os*` | AUTOSAR/OSEK vocabulary (`OsTask`, `ActivateTask`, `EventMaskType`, `ISRType`, `OS_STATUS_*`, `CONFIG_RT_FRAMEWORK_*`) | standard AUTOSAR/OSEK API identifiers |

Keeping `os_` for internal services avoids inventing non-standard spellings across
hundreds of internal functions while keeping file names (`hkos_`) and module-level
macros (`HKOS_`) consistent.

## Invariants

1. **Responsibility boundaries.** Each module lives in one `src/` and `inc/`
   directory; cross-module calls go through public or declared internal headers.
2. **Flat include resolution.** Includes name headers by base name. Every
   directory that holds headers must therefore stay on the include path, and no
   two headers may share a base name. `tools/check_includes.py` enforces both,
   plus "every header is reachable from something".
3. **Public surface is explicit.** `hkos_cpuset.h` and `hkos_isolate.h` are
   included by consumers outside this tree (integration code and generated
   configuration); the checker carries their module stems in `PUBLIC_API_STEMS`
   so that their reachability status is explicit.

## Verification

```sh
python3 tools/check_includes.py
```

Run the checker after any edit under `src/` or `inc/`.
