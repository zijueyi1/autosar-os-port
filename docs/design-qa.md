# Design Q&A

Architectural and verification trade-offs grounded in the current tree. Items
that cannot be verified without a NuttX target build and configuration generator
are marked as open rather than guessed.

## Q1. What is `host/` for, if the kernel framework itself cannot be built here?

It is the only part of the tree where runtime assertions execute on every host
build. Six OS-independent components can be verified directly on the host: the
intrusive list (`inc/hkos_list.h`), the packed status-code algebra
(`inc/hkos_types.h` and `host/include/hk_status.h`), the C11 atomic
read-modify-write port (`host/include/hk_atomic.h`), `offsetof`-based container
recovery (`inc/sched/hkos_schedtable.h` and `host/include/hk_container.h`), the
shared pure-C11 kernel arithmetic helpers (`inc/hkos_arith.h`), and the shared
lock-free mempool freelist helpers (`inc/hkos_mempool_core.h`).

Exercising them on the host surfaces concrete preconditions that static reading
misses:

1. `hk_atomic.h` fixes the read-modify-write and ordering contract that the
   NuttX target delegates to `Compiler.h`, and tests it under 4-thread
   contention.
2. `inc/hkos_arith.h` and `inc/hkos_mempool_core.h` put counter period
   wraparound, schedule-table deviation clamping, relative-offset overflow checks,
   saturating counters, and lock-free pool-block freelist mechanics (init,
   aligned alloc, watermark tracking, bounds-checked free, and double-free
   rejection) into pure-C11 headers included directly by both `src/` modules and
   `host/src/hk_{arith,mempool}_check.c` (7 selftest cases total).
3. Edge cases such as `os_list_insert`'s precondition against NULL successor
   pointers, `StatusType` base-mask overflow protection in
   `OS_STATUS_TYPE_CONVERSION`, and `register_t` typedef collisions on
   Darwin/BSD are caught and pinned with explicit notes and assertions.

The host build gives an honest boundary: the portable subset, direct macro checks
(`inc/hkos_types.h`, `inc/sched/hkos_schedtable.h`), and shared pure-C11 helpers
compile with `-Wall -Wextra -Wpedantic -Werror` and pass 7/7 self-test cases
(`ctest` 1/1), while the 29 NuttX `src/` translation units are verified
statically and catalogued by first blocker in `docs/host-build-matrix.md`.

## Q2. Why are both the access expression and the table symbol named together?

Because separating the storage symbol from its accessor leaves a one-off vendor
macro/table shape scattered across call sites. Both halves are unified under the
module naming scheme:

```c
/* inc/mem/hkos_isolate_internal.h */
extern const uint8 *const hkos_prot_owner_table[];

/* src/mem/hkos_isolate.c — single index site */
FUNC(ApplicationType, OS_CODE)
isolate_owner_of_func_on_core(uint32_t func_id, CoreIdType core_id)
{
	return (ApplicationType)hkos_prot_owner_table[func_id][core_id];
}

/* call site: both dimensions named, core passed explicitly */
const ApplicationType app_id = isolate_owner_of_func_on_core(func_id, os_get_core_id());
```

Making `isolate_owner_of_func_on_core(func_id, core_id)` take `core_id` as an
explicit parameter and reading `hkos_prot_owner_table` in one function gives the
2D lookup a single contract point. Because the table is emitted by an external
configuration generator, `inc/mem/hkos_isolate_internal.h` documents the symbol
name `hkos_prot_owner_table` as an explicit integration requirement (satisfied by
configuring generator output or adding a one-line alias).

## Q3. Why parameterize the startup core barrier by phase?

Encoding the barrier point in function names (`..._phase_one` / `..._phase_two`)
tells a caller nothing about what the barrier synchronizes and forces a new
function, flag word, and declaration for each additional barrier point. Making
the phase an argument simplifies both declaration and storage:

```c
typedef enum {
    OS_CORE_BARRIER_BRINGUP = 0,
    OS_CORE_BARRIER_ONLINE,
    OS_CORE_BARRIER_COUNT
} os_core_barrier_phase_t;

FUNC(void, OS_CODE) os_core_barrier_enter(os_core_barrier_phase_t phase);
```

Backed by `Atomic g_core_barrier_flags[OS_CORE_BARRIER_COUNT]`, adding another
barrier requires only one enumerator. The underlying spin primitive
(`os_core_sync_all_cores`: set own core bit, spin until all enabled core bits
are set) is unchanged, and single-core builds still compile the call away via
`#define os_core_barrier_enter(phase) ((void)(phase))`.

## Q4. Why split schedule-table and syscall-wrapper logic into five units each?

Because monolithic 1,500-line translation units obscure internal seams.
Partitioning them by concern makes each unit's responsibility immediately clear:

* **Schedule table (`src/sched/hkos_schedtable_*.c`)**: `lookup` (194 lines:
  definition, id resolution, validity), `sync` (475 lines: global time
  synchronisation, deviation update and reduction), `ctrl` (542 lines: start/stop
  transitions, status query, expiry callback), `chain` (318 lines: chaining and
  application-id masking), and `boot` (356 lines: construction, autostart
  variants, kill).
* **API surface (`src/syscall/hkos_wrap_*.c`)**: `gate` (111 lines: crossing
  decision and error reporting), `task` (509 lines), `sched` (382 lines),
  `sync` (502 lines), and `ioc` (224 lines).

Shared helpers that cross a file boundary within a module gain external linkage
and declarations in the module's internal header — eight helpers in
`inc/sched/hkos_schedtable_internal.h` and one (`syscall_is_required`) in
`inc/syscall/hkos_wrap_internal.h`.

What host checks do *not* establish is that the 29 NuttX `src/` translation units
link or meet timing deadlines on target hardware. Without NuttX headers and the
configuration generator, target linking remains unverified and is tracked as open.

## Q5. What does the `offsetof` container recovery cost, and what does it forbid?

It costs nothing at run time — one subtraction of a compile-time constant — and
it forbids four things, each of which is asserted directly against
`OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR` from `inc/sched/hkos_schedtable.h` over
the real `os_schedtable_cfg_t` layout in `host/src/hk_container_check.c` rather
than as a warning in a comment:

1. **No indirection.** The action record must be embedded in the configuration
   structure, not pointed at. A pointer member would make the arithmetic
   meaningless.
2. **The address must belong to a real object.** The trick works because the
   callback receives the address of the embedded member. Hand it a *copy* of the
   action record and the subtraction lands in unrelated memory; the check
   asserts exactly that failure mode so it cannot be discovered in the field.
3. **The layout must be fixed at compile time.** Configuration structures built
   at run time (or with a trailing flexible array that shifts members) break the
   constant. This is the real reason the framework's configuration tables are
   static arrays generated off-line.
4. **Read-only configuration, mutable instance.** Callbacks such as
   `schedule_table_action_callback` (`src/sched/hkos_schedtable_ctrl.c:489`)
   bind the recovered configuration as `const os_schedtable_cfg_t *` and reach
   mutable runtime state exclusively through `cfg_ptr->instance` so the static
   configuration descriptor stays read-only.

The benefit in exchange: the timer callback needs no side table, no lookup and no
extra argument, and the schedule-table configuration remains a single object per
table. That trade is defensible only in a statically configured system, which is
what an AUTOSAR CP configuration is.

## Q6. Why keep the `os_` internal prefix alongside `hkos_` file names and `OS_` public macros?

Each prefix carries a distinct role across the tree:

| Namespace | Applies to | Count in `src/` + `inc/` | How it is checked |
|---|---|---|---|
| `hkos_` | module file names, shared pure-C11 helpers (`hkos_arith.h`, `hkos_mempool_core.h`), integration tables | 95 files | `find src inc -name 'hkos_*' \| wc -l` |
| `HKOS_` | macros, header guards, link-section helpers | 72 symbols | `grep -rhoE 'HKOS_[A-Za-z0-9_]+' src inc \| sort -u \| wc -l` |
| `os_` | internal kernel services (`os_activate_task`, `os_core_barrier_enter`, ...) | 270 functions | internal OSEK/VDX service prefix |
| `OS_` / `Os*` | AUTOSAR/OSEK standard API and status symbols | 472 / 7 | standard vocabulary kept intact |

Keeping `os_` for internal kernel services preserves readable OSEK/VDX service
names across hundreds of internal functions without creating churn across every
call site, while `hkos_` and `HKOS_` unify all filenames, header guards, and
module-level macros. Standard `OS_` / `Os*` AUTOSAR identifiers remain untouched
so external callers bind to expected API names.

This boundary is a design judgement based on standard OSEK/VDX conventions rather
than a cross-codebase survey across unrelated OSEK implementations.

## Q7. Where is the boundary between host-verified extraction and target-side MPU/timing verification?

The memory-protection and trap paths illustrate the exact boundary between what
this workspace verifies and what requires a target NuttX build.

On the isolation path (`src/mem/hkos_isolate.c`):

```c
/* inc/mem/hkos_isolate_internal.h */
extern const uint8 *const hkos_prot_owner_table[];

/* src/mem/hkos_isolate.c:40 — single index site */
FUNC(ApplicationType, OS_CODE)
isolate_owner_of_func_on_core(uint32_t func_id, CoreIdType core_id)
{
	return (ApplicationType)hkos_prot_owner_table[func_id][core_id];
}

/* src/mem/hkos_isolate.c:53 — explicit 2D call site */
const ApplicationType app_id = isolate_owner_of_func_on_core(func_id, os_get_core_id());
```

The table remains per-core × per-function so the same protected function can
belong to different OS-Applications on different cores, while routing all reads
through `isolate_owner_of_func_on_core`. Meanwhile, `isolate_ppc_enter_handler`
and `isolate_ppc_exit_handler` retain the save/restore order (application config,
`mpu_access_right`, MPU set number) via `up_syscall_set_prev_privilege` and
`up_mpu_switch_access_right`, and `hkos_ppc_handler` (`src/mem/hkos_isolate.c:107`)
dispatches on `ISOLATE_PPC_FLAG_CALL_ENTER` / `_EXIT`.

Two structural facts bound any claim about that path:

* `hkos_ppc_handler` (`src/mem/hkos_isolate.c:107`) has no caller inside `src/`
  or `inc/` — it is invoked from the target trap vector. Similarly,
  `isolate_ppc_is_needed` (`inc/mem/hkos_isolate.h:27`, `src/mem/hkos_isolate.c:98`)
  currently returns `true` behind the TODO at lines 100–102.
* The underlying `up_*` primitives (`up_mpu_switch_access_right` at six sites
  across `hkos_hook.c`, `hkos_isr.c`, and `hkos_isolate.c`) belong to the NuttX
  architecture port, which is not bundled here.

Three target-side checks would settle full semantic behaviour beyond host
verification:

| Forcing condition | Visible here | What full verification needs |
|---|---|---|
| a protected function trapping across an OS-Application boundary | the handlers and `hkos_prot_owner_table`; not the trap entry | a Cortex-R or QEMU target, a `protected` call, and an observed trap |
| a schedule-table/counter interaction surviving a protection switch | call sites: `schedule_table_action_callback` (`src/sched/hkos_schedtable_ctrl.c:486`) armed via `os_counter_add_rel_action` (`:119`) and `os_counter_add_abs_action` (`:184`) | generated configuration plus a counter expiry crossing an OS-Application on a target |
| time protection (execution-budget enforcement) | none in `src/` or `inc/` | a target configuration where the OS/BSW enforces execution budgets |

## Open questions this tree cannot answer yet

Two topics cannot be settled solely from this tree without target NuttX and
configuration-generator artefacts:

* **Why the syscall gate needs both conditions.** `syscall_is_required()`
  (`src/syscall/hkos_wrap_gate.c:63`) returns `TRUE` when
  `up_is_privilege_mode() == FALSE`, and again — under
  `CONFIG_RT_FRAMEWORK_MEMORY_PROTECTION` — when `up_get_mpu_set() != 0U`. Which
  state runs privileged while holding a non-zero MPU set depends on the NuttX
  architecture implementation of those two `up_*` queries and the OS-Application
  switch sequence.
* **Why a limit on the schedule table's next step may shorten a period.** The tree
  holds the arming arithmetic (`os_counter_add_abs_action(&cfg_ptr->action_config,
  os_counter_add(start, os_get_sched_table_initial_offset(...)))` at
  `src/sched/hkos_schedtable_ctrl.c:184`) and chaining hand-off (`stbl->next` at
  `src/sched/hkos_schedtable_boot.c:83`), while period configuration lives in
  generated `schedtable_cfg.h` tables and the NuttX `hrtimer.h` backend.

## Measurements this log is waiting on

| Measurement | Would settle | Needed by |
|---|---|---|
| full NuttX target build (NuttX tree + generated `*_cfg.h`) compiling and linking all 29 `src/` translation units | whether all split helpers and the two renamed integration symbols (`hkos_compiler_cfg.h`, `hkos_prot_owner_table`) link cleanly | Q2, Q4, Q7 |
| an ISR's worst-case latency on the target core | whether the split ISR path meets target timing deadlines | Q4 |
| a `protected` call trapping across an OS-Application boundary | whether `hkos_prot_owner_table` and the PPC handlers switch MPU regions in the required order | Q7 |
| a counter expiry whose action crosses an OS-Application | whether schedule-table/counter actions survive protection transitions | Q7 |
| a target build with execution-budget enforcement | whether time protection is implemented at the target BSW/arch layer | Q7 |
