# Build notes: what builds here, what cannot, and why

## Verdict first

The kernel and compatibility-layer sources (`src/` + `inc/`) **cannot be compiled
in this environment**, and this repository does not claim otherwise. What *is*
built and tested on the host is `host/` together with the direct-included shared
headers (`inc/hkos_list.h`, `inc/hkos_types.h`, `inc/sched/hkos_schedtable.h`,
`inc/hkos_arith.h`, and `inc/hkos_mempool_core.h`): pure-C11 data structures,
status-code algebra, C11 atomic port, container recovery, overflow-safe kernel
arithmetic/boundary helpers, and lock-free pool-block freelist checks verified
with assertions.

```sh
cmake --preset host && cmake --build --preset host   # 0 warnings (-Wall -Wextra -Wpedantic -Werror)
./build/host/hk_host_selftest                        # 7 case(s), 0 failure(s)
ctest --test-dir build/host --output-on-failure      # 1/1 passed
```

## Measured dependency census

Measured directly across `src/` (29 files, 10,509 lines) and `inc/` (66 files):

| Measure | Value |
|---|---|
| `src/*/*.c` | 29 files, 10,509 lines |
| `inc/**/*.h` | 66 files (60 in module directories + 6 in `inc/` root) |
| `.c` including `<nuttx/config.h>` | **27 / 29** |
| `.c` including anything under `nuttx/` | **28 / 29** (`hkos_syscall.c` includes `<nuttx/irq.h>`) |
| `.c` avoiding `nuttx/` that still needs NuttX | 1 (`hkos_resource.c` includes `"sched.h"`, `${NUTTX_DIR}/sched/sched.h`) |
| headers including anything under `nuttx/` | 41 / 66 |
| distinct `#include` targets across `src/` + `inc/` | 102 |
| external headers not bundled in this repository | **38** (31 NuttX/generator + 7 libc headers) |

The 31 non-libc external headers split into four families:

1. NuttX: `nuttx/config.h`, `nuttx/sched.h`, `nuttx/irq.h`, `nuttx/event.h`,
   `nuttx/hrtimer.h`, `nuttx/semaphore.h`, `nuttx/spinlock.h`,
   `nuttx/sched_note.h`, `nuttx/signal.h`, `nuttx/compiler.h`, `nuttx/arch.h`,
   `nuttx/nuttx.h`, `arch/irq_dispatch.h`, `arch/trap.h`, `sched.h`,
   `sched/sched.h`, `task/task.h`.
2. Target runtime types: `Os.h`, `Os_Types.h`, `Compiler.h`
   (provides `Atomic`, `Os_AtomicOr`, `Os_AtomicAnd`, `StatusType`, `E_OS_*`,
   `FUNC`, `OS_CODE`, and reference-table declaration macros).
3. Generated configuration: `core_cfg.h`, `task_cfg.h`, `isr_cfg.h`,
   `counter_cfg.h`, `schedtable_cfg.h`, `ipicall_cfg.h`, `mempool_cfg.h`,
   `mempool_lcfg.h`, `isolate_ppc_cfg.h`, `application_cfg.h`.
4. `memmap.h` and `hkos_compiler_cfg.h` — the AUTOSAR memory-section mechanism
   (`#define OS_START_SEC_CODE` / `#include "memmap.h"` appears 40+ times). No
   template for `hkos_compiler_cfg.h` is bundled here, so emitting or aliasing
   it under that name is an explicit target integration requirement.

Families 2–4 come from the AUTOSAR configuration generator at target
integration time. Family 1 is a NuttX source tree. Neither is bundled in this
workspace, so there is no configuration of preprocessor defines that makes the
29 `src/` translation units compile here.

## Why the NuttX target build cannot run standalone here

* On a target system, the kernel library is compiled inside a NuttX application
  build via `nuttx_add_library(rt_framework STATIC)`, consuming `NUTTX_DIR`,
  `NUTTX_APPS_DIR`, `APPS_DIR`, and `GENDATA_DIR` from the parent build.
* Target configuration selects `RT_FRAMEWORK_*` switches and defaults core count
  to `BMP_NCPUS`, a NuttX symbol.
* Strict GNU flags (`-Werror -Wextra -pedantic -Wstrict-prototypes`) assume the
  generated `*_cfg.h` headers and target `Compiler.h` are present.

## What the host shim is, and what it deliberately is not

`host/hostshim/nuttx/config.h` is the entire NuttX surface the host-compiled
units read. It defines feature switches only — no types, no functions, no
behaviour:

```c
#define CONFIG_RT_FRAMEWORK 1
#define CONFIG_RT_FRAMEWORK_ERROR 1
#define CONFIG_RT_FRAMEWORK_MULTIAPP 1
#define CONFIG_RT_FRAMEWORK_SCHTBL 1
#define CONFIG_RT_FRAMEWORK_SYSCALL 1
/* ... one line per switch the host-built units actually read ... */
#define CONFIG_RT_FRAMEWORK_NCORES 2
#define CONFIG_SMP 1
```

Its header comment states the rule that keeps it honest: a symbol may be added
only when a host unit reads it, never to make a wider compile "work". A shim
that quietly grows into a fake NuttX would turn an honest partial build into a
misleading one.

## Host-testable units and shared pure-C11 helpers

| Unit | Kernel counterpart | Why it is OS-free |
|---|---|---|
| list (`host/src/hk_list_check.c`) | includes `inc/hkos_list.h` **directly** | Five pointer operations; names `u8_t` from `Os_Types.h` and nothing from the OS. |
| status-macro (`host/src/hk_upstream_check.c`) | includes `inc/hkos_types.h` **directly** | Status packing is a macro over integers; the header parses on host, so the macro is asserted rather than copied. |
| `host/include/hk_status.h` + `host/src/hk_status.c` | delegates to `OS_STATUS_TYPE_CONVERSION` in `inc/hkos_types.h` | Pure bit packing: variant in the high half, base OSEK code in the low half, with overflow masking verified against high-bit base inputs. No OS call involved. |
| `host/include/hk_atomic.h` + `host/src/hk_atomic_port.c` | `inc/hkos_atomic.h` plus `Os_AtomicOr`/`Os_AtomicAnd` from `Compiler.h` | Single-word read-modify-write contract implemented via C11 `<stdatomic.h>`. |
| container (`host/src/hk_container_check.c`) | includes `inc/sched/hkos_schedtable.h` **directly** | Exercises `OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR` over `os_schedtable_cfg_t`, cross-checked against `HK_CONTAINER_OF` and copied-member hazards. |
| `inc/hkos_arith.h` + `host/src/hk_arith_check.c` | included **directly** by both `src/` and `host/` | Pure C11 counter wraparound, schedule-table deviation/offset/sync/mask, saturating counters, and mempool block/freelist checks with zero NuttX or generated-header dependencies. |
| `inc/hkos_mempool_core.h` + `host/src/hk_mempool_check.c` | included **directly** by `src/mem/hkos_mempool.c` and `host/` | Pure C11 lock-free pool-block freelist helpers: pool init, aligned alloc, watermark tracking, bounds-checked free, cross-pool rejection, and double-free rejection. |

Deliberately **not** compiled on host: anything that calls `up_*` (privilege,
MPU, syscall trap), anything reading `os_*_cfg_ref_table` (generated config),
and every `FUNC()`-wrapped public service inside `OS_START_SEC_CODE`/`memmap.h`
sections. `docs/host-build-matrix.md` lists the first blocker for each blocked
file.

## One copy rule: the host tests shared headers directly

Every unit under `host/` either (a) tests a host-only port or (b) includes the
framework header directly (`inc/hkos_list.h`, `inc/hkos_types.h`,
`inc/sched/hkos_schedtable.h`, `inc/hkos_arith.h`, `inc/hkos_mempool_core.h`).
In particular, `inc/hkos_arith.h` and `inc/hkos_mempool_core.h` hold the exact
pure-C11 helper functions called by `inc/sched/hkos_counter.h`,
`src/sched/hkos_schedtable_*.c`, `src/mem/hkos_mempool.c`, and
`src/ipc/hkos_ioc.c`, so the host regression suite (`host/src/hk_arith_check.c`
and `host/src/hk_mempool_check.c`) executes the identical logic that the kernel
TUs compile against rather than a separate copy.

| Host addition | Where | Why it is not a fake |
|---|---|---|
| `CONFIG_*` switches | `host/hostshim/nuttx/config.h` | Feature-switch constants only; gated by a strict "host unit reads it" rule |
| base type names, OSEK base codes, enum/parse placeholders | `host/hostshim/Os_Types.h` | Standard names (`ScheduleTableStatus` tag included); extended status *values* are marked as parse placeholders and no unit asserts on them |
| `nxevent_mask_t`, `irqstate_t`, `irqlevel_t`, `struct hrtimer_s`, `struct hrtimer_queue_s` | `host/hostshim/nuttx/{event,sched,irq,hrtimer}.h` | Type names only; no NuttX function is declared or simulated |
| do-nothing `memmap.h` | `host/hostshim/memmap.h` | An empty `memmap.h` is a valid default configuration of AUTOSAR memory sections |
| — | *absent*: `Compiler.h` | Deliberately not shimmed: it supplies semantics (`Os_AtomicOr`, `FUNC`, `inline_function`). That contract lives in `host/include/hk_atomic.h` instead |

The consequence of holding that line is visible in `docs/host-build-matrix.md`:
22 of 66 framework headers cannot be parsed because `'Compiler.h'` is missing
(42 blocked in total), and none of the 29 `src/` translation units compile on
host.

### Which host unit is which kind of evidence

| Unit | Kernel counterpart | Kind of evidence | Notes |
|---|---|---|---|
| list | `inc/hkos_list.h` | **included directly** | Exercises `os_list_*` |
| status-macro (`hk_upstream_check.c`) | `inc/hkos_types.h` | **included directly** | Pins `OS_STATUS_TYPE_CONVERSION` and named codes |
| arith (`hk_arith_check.c`) | `inc/hkos_arith.h` | **shared pure-C11 header** | Identical code path shared between `src/` and `host/` |
| mempool (`hk_mempool_check.c`) | `inc/hkos_mempool_core.h` | **shared pure-C11 header** | Identical lock-free freelist init/alloc/bounds-checked free/double-free/watermark path shared with `src/mem/hkos_mempool.c` |
| status (decode, naming) | `OS_STATUS_TYPE_CONVERSION` | **included directly** + decode | Calls `hk_status_make` and `OS_STATUS_TYPE_CONVERSION`, including high-bit overflow masking |
| atomic port | `inc/hkos_atomic.h` | port of a contract | `Compiler.h` is absent; `hk_atomic_check.c` stresses C11 `<stdatomic.h>` under 4-thread contention |
| container | `OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR` | **included directly** | Includes `inc/sched/hkos_schedtable.h` (scoped `FUNC` + parse-only `nuttx/hrtimer.h`) and asserts `OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR(&cfg.action_config) == &cfg` |

### A portability finding in `inc/hkos_types.h`

`inc/hkos_types.h` typedefs `register_t` as `uintptr_t`. Darwin/BSD system
headers (`<arm/types.h>`, reached through `<stdio.h>`) already typedef
`register_t` as `int64_t`, so `inc/hkos_types.h` collides with the platform as
soon as a host translation unit includes both. The host units work around it
with a scoped `#define register_t hkos_register_t` around the include while
leaving `inc/hkos_types.h` untouched.

## Findings from the extraction

1. **`os_list_insert` has an undocumented precondition**: it writes
   `before_node->prev` without a NULL check, so inserting *after the tail*
   dereferences NULL. Framework callers only insert between existing nodes, but
   it is a latent precondition for reuse and is documented in `hk_list_check.c`.
2. **The list stores only its tail.** Walking forward requires rewinding via
   `prev` first. Ready-queue callers in the framework therefore reach nodes
   through `OS_LIST_LAST` or an instance pointer stored in the object.
3. **The status space is packed, not enumerated.** `OS_STATUS_TYPE_CONVERSION`
   shifts by `sizeof(StatusType) * 8`, keeping the variant outside the base OSEK
   code space. `hk_status_decode`/`hk_status_base` preserve `hk_status_make(base, 0) == base`.
4. **`inc/hkos_atomic.h` is a re-export header.** It delegates `Atomic` and
   `Os_AtomicOr`/`Os_AtomicAnd` to `Compiler.h`. The host port makes that
   read-modify-write contract explicit and checks it under contention (4 threads,
   80,000 CAS increments).
5. **Counter, schedule-table, mempool, and IOC boundary math can be shared cleanly
   in pure C11.** `inc/hkos_arith.h` isolates 32-bit `max_allowed_value = UINT32_MAX`
   wraparound (64-bit period arithmetic), signed two's-complement schedule-table
   deviation clamping (preserving negative `max_shorten` direction), overflow-safe
   relative-offset bounds, phase/wait normalization, 32-bit `app_id` shift bounds,
   saturating `uint8_t` drop counts, and overflow-safe mempool block/freelist checks.
6. **Lock-free mempool pool-block freelist mechanics belong in a shared pure-C11
   header.** `inc/hkos_mempool_core.h` holds pool initialization, power-of-two
   aligned allocation, `mininum` watermark and `failed` counter tracking,
   `data_offset` peek/bounds verification, cross-pool tag rejection, and
   double-free rejection, invoked directly by both `src/mem/hkos_mempool.c` (under
   the kernel lock wrapper) and `host/src/hk_mempool_check.c`.

## Reproducing this document

```sh
# dependency census
grep -rl 'nuttx/config.h' src --include='*.c' | wc -l    # 27
grep -rl 'nuttx/' src --include='*.c' | wc -l            # 28
grep -rl 'nuttx/' inc --include='*.h' | wc -l            # 41

# static include check and matrix verification
python3 tools/check_includes.py
python3 tools/build_matrix.py --check

# host build and self-test
cmake --preset host && cmake --build --preset host
./build/host/hk_host_selftest
ctest --test-dir build/host --output-on-failure

# per-artefact section sizes (quoted in docs/flash-budget.md)
cmake --build --preset host --target size
```

## Source layout

| Directory | `.c` | `.h` | Note |
|---|---|---|---|
| `src/core/`, `inc/core/` | 5 | 16 | startup, per-core state, error domain, hooks, OS-Applications, cpuset |
| `src/sched/`, `inc/sched/` | 10 | 17 | task, thread, isr, interrupt, counter, and the five schedule-table units |
| `src/sync/`, `inc/sync/` | 3 | 10 | spinlock, lock record, event, resource |
| `src/ipc/`, `inc/ipc/` | 2 | 6 | inter-core calls, IOC |
| `src/mem/`, `inc/mem/` | 2 | 5 | memory pools, isolation |
| `src/syscall/`, `inc/syscall/` | 6 | 3 | privileged dispatch, plus the five API-surface units |
| `src/trap/`, `inc/trap/` | 1 | 3 | trap handling |
| `inc/` (root) | — | 6 | types, list, atomic, memmap, arith (`hkos_arith.h`), mempool core (`hkos_mempool_core.h`) |
| `host/src/`, `host/include/` | 11 | 4 | portable units, assertion harness, and 7-case selftest binary |
| **kernel total (`src/` + `inc/`)** | **29** | **66** | plus `host/` (11 `.c`, 4 `.h`) and `host/hostshim/` (7 headers) |

### Schedule-table and API-surface module breakdown

| Group | Split units | Lines per unit |
|---|---|---|
| `src/sched/hkos_schedtable_*.c` | `_lookup` / `_sync` / `_ctrl` / `_chain` / `_boot` | 194 / 475 / 542 / 318 / 356 |
| `src/syscall/hkos_wrap_*.c` | `_gate` / `_task` / `_sched` / `_sync` / `_ioc` | 111 / 509 / 382 / 502 / 224 |

The largest single translation unit in `src/` is `src/ipc/hkos_ipicall.c` at 993
lines, followed by `src/sync/hkos_spinlock.c` at 957.

### Static checks on `src/` and `inc/`

* **Include resolution.** `tools/check_includes.py` checks all 95 files (`29`
  `.c` + `66` `.h`) to confirm every `#include` resolves by base name or matches
  the explicit external header set (`EXTERNAL`), no two headers share a
  base name, and no non-public header is unreachable.
* **Host parse matrix.** `tools/build_matrix.py` runs `clang -fsyntax-only -std=c11`
  against all 29 `.c` and 66 `.h` files with `host/hostshim/` on the include path
  and updates `docs/host-build-matrix.md`.

These static checks establish include hygiene and header parseability, not that
the 29 NuttX `src/` translation units link or execute on target hardware.
Target compilation and linking require a NuttX kernel tree and generated
configuration headers.
