#!/usr/bin/env python3
"""Mechanical include-resolution check for the framework tree.

The framework cannot be compiled here (see docs/BUILD-NOTES.md), so every
refactor of it is verified structurally instead: each quoted #include must name a
header that exists in the tree, and each angle include must be a known system or
external header. Two additional invariants keep moves and renames safe:

  * no two headers may share a base name (the NuttX build resolves includes by
    base name through a flat include path, and this tree keeps that property);
  * every header must be reachable from at least one source or header, otherwise
    a rename has orphaned it.

Run: python3 tools/check_includes.py [--quiet]
Exit code: 0 clean, 1 problems.
"""

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Headers that legitimately come from outside this repository. Kept explicit so
# that a *new* unresolved include is a finding, not a shrug.
EXTERNAL = {
    # NuttX
    "nuttx/config.h", "nuttx/sched.h", "nuttx/irq.h", "nuttx/event.h",
    "nuttx/hrtimer.h", "nuttx/semaphore.h", "nuttx/spinlock.h",
    "nuttx/sched_note.h", "nuttx/signal.h", "nuttx/compiler.h", "nuttx/arch.h",
    "nuttx/nuttx.h", "arch/irq_dispatch.h", "arch/trap.h", "sched.h",
    "sched/sched.h", "task/task.h",
    # generator-provided types and configuration
    "Os.h", "Os_Types.h", "Compiler.h", "application_cfg.h", "core_cfg.h",
    "task_cfg.h", "isr_cfg.h", "counter_cfg.h", "schedtable_cfg.h",
    "ipicall_cfg.h", "mempool_cfg.h", "mempool_lcfg.h", "isolate_ppc_cfg.h",
    "memmap.h", "hkos_compiler_cfg.h",
    # libc
    "stddef.h", "stdint.h", "stdbool.h", "string.h", "setjmp.h", "inttypes.h",
    "syslog.h", "stdatomic.h", "pthread.h", "stdio.h", "stdlib.h",
}

# Modules whose headers are public entry points: they exist to be included by
# consumers outside this tree (integration code, generated configuration), so
# "never included here" is their normal state, not a finding. Identified by
# module stem rather than by file name so that a rename cannot silently switch
# the exception off.
PUBLIC_API_STEMS = {
    "cpuset",
    "isolate",
}


def module_stem(header_name):
    """hkos_task_internal.h -> task, hkos_core_types.h -> core."""
    stem = header_name[:-2]
    for prefix in ("hkos_",):
        if stem.startswith(prefix):
            stem = stem[len(prefix):]
            break
    for suffix in ("_internal", "_types"):
        if stem.endswith(suffix):
            stem = stem[: -len(suffix)]
            break
    return stem

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.MULTILINE)


def walk_tree():
    files = []
    for base in ("src", "inc"):
        for dirpath, _dirnames, filenames in os.walk(os.path.join(ROOT, base)):
            for name in filenames:
                if name.endswith((".c", ".h")):
                    files.append(os.path.join(dirpath, name))
    return sorted(files)


def main():
    quiet = "--quiet" in sys.argv
    files = walk_tree()
    basenames = {}
    problems = []

    for path in files:
        base = os.path.basename(path)
        basenames.setdefault(base, []).append(path)

    for base, paths in sorted(basenames.items()):
        if len(paths) > 1 and base.endswith(".h"):
            problems.append("duplicate header base name %s: %s" % (base, ", ".join(paths)))

    known = set(basenames) | EXTERNAL
    included = set()

    for path in files:
        with open(path, encoding="utf-8", errors="replace") as handle:
            text = handle.read()
        for target in INCLUDE_RE.findall(text):
            if "/" in target and target not in EXTERNAL:
                problems.append("%s: non-flat include %r" % (os.path.relpath(path, ROOT), target))
                continue
            if target not in known:
                problems.append("%s: unresolved include %r" % (os.path.relpath(path, ROOT), target))
            if target in basenames:
                included.add(target)

    public_api = set(b for b in basenames if b.endswith(".h") and module_stem(b) in PUBLIC_API_STEMS)
    orphan_headers = sorted(set(b for b in basenames if b.endswith(".h")) - included - public_api)
    for base in orphan_headers:
        problems.append("header never included: %s (%s)" % (base, basenames[base][0]))

    if not quiet:
        print("checked %d files, %d header names, %d external names" % (len(files), len(basenames), len(EXTERNAL)))

    if problems:
        for problem in problems:
            print("PROBLEM: " + problem)
        print("FAILED: %d problem(s)" % len(problems))
        return 1
    if not quiet:
        print("OK: every include resolves, no duplicate header names, no orphans")
    return 0


if __name__ == "__main__":
    sys.exit(main())
