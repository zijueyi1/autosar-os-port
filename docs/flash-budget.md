# Section budget

This project is not a single-image firmware, so there is no flash budget in the
usual sense. What is worth tracking is the size of each host-side artefact: the
portable units are supposed to stay small enough to read in one sitting, and a
sudden jump means non-portable payload slipped into a host unit.

Measure with:

```sh
cmake --build --preset host --target size
```

## Baseline

`hk_host_selftest` (macOS arm64, Apple clang 21, RelWithDebInfo, `size -m`):

| Section | Bytes |
|---|---|
| `__text` | 15,680 |
| `__cstring` | 4,963 (path-dependent via `__FILE__` in `HK_CHECK`) |
| `__const` (`__TEXT`) | 120 |
| `__const` (`__DATA_CONST`) | 72 |
| `__unwind_info` | 144 |
| `__stubs` | 96 |
| `__got` | 80 |
| `__bss` | 4 |

Objects in `libhk_core.a` (10 objects; `__text` sum 15,212 B):

| Object | `__text` | `__bss` | Note |
|---|---|---|---|
| `hk_check.c.o` | 100 | 4 | assertion harness |
| `hk_list_check.c.o` | 740 | 0 | list checks exercising `inc/hkos_list.h` directly |
| `hk_status.c.o` | 76 | 0 | status-code decode/naming layer |
| `hk_status_check.c.o` | 1,684 | 0 | status checks (648-pair collision matrix + base-mask overflow checks) |
| `hk_atomic_port.c.o` | 72 | 0 | C11 atomic port |
| `hk_atomic_check.c.o` | 1,568 | 0 | atomic checks incl. the 4-thread contention case |
| `hk_container_check.c.o` | 20 | 0 | `OS_GET_SCHEDTABLE_CFG_BY_ACTION_ADDR` checks over `inc/sched/hkos_schedtable.h` (constant-folded) |
| `hk_upstream_check.c.o` | 780 | 0 | assertions on `inc/hkos_types.h` status macros |
| `hk_arith_check.c.o` | 776 | 0 | host regression checks for shared `inc/hkos_arith.h` |
| `hk_mempool_check.c.o` | 9,396 | 0 | behavioral checks for shared `inc/hkos_mempool_core.h` (86 `HK_CHECK` expansions) |

Numbers are from `size -m`, which reports Mach-O sections; on ELF hosts the same
target prints `.text`/`.data`/`.bss` and the values will not be comparable across
platforms. That is expected: the table tracks host-side code volume on this
toolchain rather than a cross-platform constant.

## Rules

1. Any change that adds a host unit updates the table above with the measured
   values.
2. A single portable unit above 400 bytes of `__text` is a signal to split it,
   not a hard failure — the portable implementation units (`hk_status.c.o`,
   `hk_atomic_port.c.o`) stay compact while test suites (`*_check.c.o`) expand
   `HK_CHECK` assertions and inlined helpers.
3. Nothing in this file may be quoted as a flash figure for a real target. The
   framework's own target budget would need a NuttX configuration, which this
   environment does not have (see `docs/BUILD-NOTES.md`).
