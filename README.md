# autosar-os-port — host-testable extraction and layered layout of an AUTOSAR CP compatibility layer

[![CI](https://github.com/zijueyi1/autosar-os-port/actions/workflows/ci.yml/badge.svg)](https://github.com/zijueyi1/autosar-os-port/actions/workflows/ci.yml)

An AUTOSAR Classic Platform (CP) OS compatibility layer organized by module
responsibility, paired with host-compilable C11 portable units and shared
pure-C11 kernel arithmetic helpers. It is *not* an operating system, and it is
*not* a certified AUTOSAR stack.

> Extraction of the OS-independent core primitives and module layering of an
> Apache-2.0 AUTOSAR CP compatibility layer (`src/` + `inc/`), paired with
> host-compilable units (`host/`) and shared pure-C11 helpers (`inc/hkos_arith.h`,
> `inc/hkos_mempool_core.h`) verified by assertions: the intrusive list, packed
> status-code algebra, C11 atomic port, `offsetof` container recovery against
> `inc/sched/hkos_schedtable.h`, counter/schedule-table/mempool arithmetic
> checks, and lock-free pool-block freelist lifecycle checks. The 29 NuttX
> kernel translation units under `src/` depend on `<nuttx/config.h>` and
> generated `*_cfg.h` headers not bundled here, so they are verified statically
> (`tools/check_includes.py` and `tools/build_matrix.py`) rather than compiled
> on the host — see [`docs/BUILD-NOTES.md`](docs/BUILD-NOTES.md).

## Why it is worth reading

* **Explicit boundary between host-verified logic and target-only NuttX code.**
  Rather than stubbing out NuttX or pretending that the whole RTOS builds on
  macOS/Linux, [`docs/host-build-matrix.md`](docs/host-build-matrix.md) records
  the exact first blocker for each of the 29 `src/` translation units and 42
  blocked headers, while compiling and testing everything that can genuinely run
  without target hardware.
* **Shared pure-C11 helpers (`inc/hkos_arith.h`, `inc/hkos_mempool_core.h`)
  tested identically on host and kernel paths.** Counter 32-bit period
  wraparound, two's-complement schedule-table deviation clamping, overflow-safe
  relative-offset validation, phase/wait normalization, saturating drop counters,
  and lock-free mempool init/alloc/bounds-checked free/double-free rejection/
  watermark tracking live in `inc/hkos_arith.h` and `inc/hkos_mempool_core.h`
  with zero NuttX or generated-header dependencies, included directly by both
  `src/` modules and `host/src/hk_{arith,mempool}_check.c`.
* **Responsibility-based 7-module layering with mechanically checked includes.**
  `src/` and `inc/` are organized into `core/`, `sched/`, `sync/`, `ipc/`,
  `mem/`, `syscall/`, and `trap/`, with `tools/check_includes.py` enforcing flat
  header base-name uniqueness, known external header validation, and zero orphaned
  headers across all 95 kernel files.
* **Host-side portable units with explicit contracts.** `host/` includes
  `inc/hkos_list.h`, `inc/hkos_types.h`, and `inc/sched/hkos_schedtable.h`
  directly ("one copy rule"), provides a C11 `<stdatomic.h>` port
  (`hk_atomic.h`) tested under 4-thread contention, verifies
  `OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR` over real `os_schedtable_cfg_t`
  including copied-action hazards, and tests packed status-code round-trips and
  base-mask overflow protection (`hk_status.h` + `OS_STATUS_TYPE_CONVERSION`).
* **Decomposed seams and clean integration points.** The schedule-table logic is
  split into five focused units (`_lookup`, `_sync`, `_ctrl`, `_chain`, `_boot`)
  and the syscall API surface into five units (`_gate`, `_task`, `_sched`,
  `_sync`, `_ioc`); protected-function ownership lookup routes through
  `isolate_owner_of_func_on_core` over `hkos_prot_owner_table`, and multicore
  startup barriers are parameterized via `os_core_barrier_enter(os_core_barrier_phase_t)`.

## Build and checks

Host preset only (macOS arm64 / Linux, clang or gcc, CMake >= 3.20, Ninja):

```sh
python3 tools/check_includes.py
python3 tools/build_matrix.py --check
cmake --preset host
cmake --build --preset host
./build/host/hk_host_selftest
ctest --test-dir build/host --output-on-failure
```

This builds `libhk_core.a` (10 host `.c` translation units) and `hk_host_selftest`
(adding `host/src/hk_host_main.c`, 11 host `.c` files total) with
`-Wall -Wextra -Wpedantic -Werror` (0 warnings) and runs all 7 self-test
cases (`list`, `status`, `atomic`, `container`, `upstream`, `arith`, `mempool`).

### Known limitations (target NuttX build vs host build)

* **The 29 `src/` kernel translation units do not compile on the host.** 27 of 29
  include `<nuttx/config.h>`, 28 of 29 include `nuttx/*`, and all 29 depend on
  NuttX target headers (`nuttx/hrtimer.h`, `nuttx/spinlock.h`, `nuttx/signal.h`,
  etc.) and generated `*_cfg.h` / `Compiler.h` headers produced by an AUTOSAR
  configuration generator that is not bundled here.
* **Target integration naming requirements.** Two generated artefacts referenced
  by the kernel headers must be emitted or aliased under their `hkos_` names in
  a target NuttX integration: `hkos_compiler_cfg.h`
  (`inc/sync/hkos_resource_internal.h`) and `hkos_prot_owner_table`
  (`inc/mem/hkos_isolate_internal.h`).
* **Host-verified scope.** Only `host/src/*.c` together with direct-included
  `inc/hkos_list.h`, `inc/hkos_types.h`, `inc/sched/hkos_schedtable.h`, and
  shared `inc/hkos_arith.h` / `inc/hkos_mempool_core.h` are compiled and
  executed here; target linking, interrupt latency, and hardware MPU traps
  require a NuttX + Cortex-R / QEMU target environment.

## Numbers

Measured on macOS arm64 (Apple clang 21, `RelWithDebInfo`, clean tree):

| Metric | Value |
|---|---|
| `hk_host_selftest` (`size -m`) | `15,680` B `__text`, `4` B `__bss` (plus path-dependent `__cstring`) |
| `libhk_core.a` (10 objects) | `15,212` B `__text` sum (see [`docs/flash-budget.md`](docs/flash-budget.md)) |
| Host self-test suite | **7 / 7** cases pass (`list`, `status`, `atomic`, `container`, `upstream`, `arith`, `mempool`; `259` `HK_CHECK` assertions), `ctest` **1 / 1** pass |
| `tools/check_includes.py` | **95 files** (29 `.c` + 66 `.h`), 43 known external header entries, **0 problems** |
| `tools/build_matrix.py` | **0 / 29** `src/` TUs parse on host; **24 / 66** `inc/` headers parse on host; 42 blocked |
| `src/` total volume | 29 `.c` files, 10,509 lines (`hkos_ipicall.c` 993, `hkos_spinlock.c` 957) |
| Schedule-table split (`hkos_schedtable_*.c`) | `194 / 475 / 542 / 318 / 356` lines (`_lookup/_sync/_ctrl/_chain/_boot`) |
| Syscall wrapper split (`hkos_wrap_*.c`) | `111 / 509 / 382 / 502 / 224` lines (`_gate/_task/_sched/_sync/_ioc`) |

## Layout

```text
host/
  hostshim/nuttx/config.h          minimal <nuttx/config.h> feature switches only
  hostshim/Os_Types.h              parse-only base type names & state tags (no behaviour)
  hostshim/{memmap.h,nuttx/}       section default + single-type/hrtimer parse stand-ins
  include/hk_*.h                   portable unit headers (atomic, container, status, check)
  src/hk_*.c                       11 portable units, shared checks, and selftest main
inc/
  hkos_{types,list,atomic,memmap,arith,mempool_core}.h   cross-module headers and pure-C11 helpers
  <module>/                        layered module headers (core, sched, sync, ipc, mem, syscall, trap)
src/<module>/                      29 framework translation units grouped by responsibility
tools/
  check_includes.py                flat include resolution, base-name uniqueness, reachability check
  build_matrix.py                  regenerates docs/host-build-matrix.md from the tree
docs/
  BUILD-NOTES.md                   dependency census, one-copy rule, findings, module breakdown
  host-build-matrix.md             per-file host parse status and first blocker tables
  layering.md                      7-module responsibility boundaries and naming namespaces
  flash-budget.md                  host binary and libhk_core.a section-size ledger
  design-qa.md                     7 architectural trade-off decisions and open target questions
```

## Status summary

| Area | State | Evidence |
|---|---|---|
| Portable host units + shared C11 helpers | builds and passes on host | `cmake --preset host`, `hk_host_selftest` (7/7), `ctest` (1/1) |
| Include graph and flat header resolution | verified statically across 95 files | `python3 tools/check_includes.py` (0 problems) |
| Host parseability census | catalogued per file | `python3 tools/build_matrix.py --check` (0/29 sources, 24/66 headers) |
| Target NuttX build and MPU/timing tests | requires NuttX tree + generator output | documented in `docs/BUILD-NOTES.md` and `docs/design-qa.md` |

## License

Apache License 2.0. See `LICENSE` and `NOTICE`. Upstream files under `src/` and
`inc/` retain their per-file `Copyright (c) 2025 Li Auto Inc. and its affiliates`
notices, and `NOTICE` preserves the full Apache-2.0 attribution for the
HaloOS VCOS RT Framework baseline. Nothing in this repository claims automotive
certification (TÜV/ASIL) or production OS readiness.
