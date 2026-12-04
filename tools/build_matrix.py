#!/usr/bin/env python3
"""Regenerate the tables in docs/host-build-matrix.md.

For every framework source and header: try to parse it on the host with the shim
surface in host/hostshim, and report the first thing that stops it. Also census
the CONFIG_* symbols each source reads that the shim does not define.

Run: python3 tools/build_matrix.py [--write]         (rewrites docs/host-build-matrix.md)
     python3 tools/build_matrix.py --check           (fails if the doc differs verbatim)
     python3 tools/build_matrix.py --check-summary   (portable check: parseable/blocked sets match doc)
"""

import collections
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DOC = os.path.join(ROOT, 'docs', 'host-build-matrix.md')
MARK = '## Generated tables'

INC_DIRS = ['inc', 'inc/core', 'inc/sched', 'inc/sync', 'inc/ipc', 'inc/mem', 'inc/syscall',
            'inc/trap', 'host/hostshim']
INC_FLAGS = sum((['-I' + d] for d in INC_DIRS), [])


def shim_configs():
    text = open(os.path.join(ROOT, 'host/hostshim/nuttx/config.h'), encoding='utf-8').read()
    return set(re.findall(r'#define\s+(CONFIG_[A-Z0-9_]+)', text))


def parse_check(rel_path):
    cmd = ['clang', '-fsyntax-only', '-std=c11'] + INC_FLAGS + ['-Dregister_t=hkos_register_t', rel_path]
    result = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if result.returncode == 0:
        return None
    match = re.search(r'(fatal error|error): (.*)', result.stderr)
    return match.group(2).strip() if match else 'unknown error'


def dependencies(rel_path):
    text = open(os.path.join(ROOT, rel_path), encoding='utf-8', errors='replace').read()
    includes = re.findall(r'#\s*include\s*[<"]([^>"]+)[>"]', text)
    external = sorted(set(i for i in includes
                          if i.startswith(('nuttx/', 'arch/', 'Os', 'Compiler', 'memmap'))
                          or i.endswith(('_cfg.h', '_lcfg.h'))
                          or i in ('sched.h', 'sched/sched.h', 'task/task.h')))
    return external, sorted(set(re.findall(r'\bCONFIG_[A-Z0-9_]+', text)))


def main():
    shim = shim_configs()
    sources = sorted(glob.glob(os.path.join(ROOT, 'src/*/*.c')))
    headers = sorted(glob.glob(os.path.join(ROOT, 'inc/*/*.h')) + glob.glob(os.path.join(ROOT, 'inc/*.h')))
    out = [MARK, '']

    out += ['### Framework sources', '',
            '| Source | Parses on host | First blocker | External headers | `CONFIG_*` beyond the shim |',
            '|---|---|---|---|---|']
    blocked_src = 0
    for path in sources:
        rel = os.path.relpath(path, ROOT)
        external, configs = dependencies(rel)
        missing = [c for c in configs if c not in shim]
        reason = parse_check(rel)
        blocked_src += 1 if reason else 0
        out.append('| `%s` | %s | %s | %s | %s |' % (
            rel,
            'no' if reason else 'yes',
            ('`%s`' % reason.replace('|', '\\|')[:70]) if reason else '—',
            ', '.join('`%s`' % e for e in external) or '—',
            ', '.join('`%s`' % c for c in missing) or '—'))
    out += ['', '**%d of %d framework sources parse; %d blocked.**' % (
        len(sources) - blocked_src, len(sources), blocked_src), '']

    ok, rows, census = [], [], collections.Counter()
    for path in headers:
        rel = os.path.relpath(path, ROOT)
        reason = parse_check(rel)
        if reason is None:
            ok.append(os.path.basename(rel))
        else:
            census[reason] += 1
            rows.append((rel, reason))

    out += ['### Framework headers', '',
            'Parse OK (%d): %s' % (len(ok), ', '.join('`%s`' % h for h in ok)), '',
            '### Blocker census for the %d headers that do not parse' % len(rows), '',
            '| Missing dependency | Headers blocked |', '|---|---|']
    for reason, count in census.most_common():
        out.append('| `%s` | %d |' % (reason.replace('|', '\\|'), count))
    out += ['', '### Per-header detail', '', '| Header | First blocker |', '|---|---|']
    for rel, reason in rows:
        out.append('| `%s` | `%s` |' % (rel, reason.replace('|', '\\|')))
    out.append('')

    body = '\n'.join(out)
    if '--check-summary' in sys.argv:
        existing = open(DOC, encoding='utf-8').read()
        src_line = '**%d of %d framework sources parse; %d blocked.**' % (
            len(sources) - blocked_src, len(sources), blocked_src)
        hdr_line = 'Parse OK (%d): %s' % (len(ok), ', '.join('`%s`' % h for h in ok))
        blk_line = '### Blocker census for the %d headers that do not parse' % len(rows)
        missing_lines = [ln for ln in (src_line, hdr_line, blk_line) if ln not in existing]
        if missing_lines:
            print('docs/host-build-matrix.md summary mismatch:')
            for ln in missing_lines:
                print('  actual:', ln)
            return 1
        print('docs/host-build-matrix.md summary matches (%s; %d headers parse OK, %d blocked)' % (
            src_line.strip('*'), len(ok), len(rows)))
        return 0

    if '--check' in sys.argv:
        existing = open(DOC, encoding='utf-8').read()
        head = existing.split(MARK)[0]
        if head.rstrip() + '\n\n' + body.strip() != existing.rstrip() + '\n' and body.strip() not in existing:
            print('docs/host-build-matrix.md is stale; rerun tools/build_matrix.py')
            return 1
        print('docs/host-build-matrix.md is current')
        return 0

    existing = open(DOC, encoding='utf-8').read()
    head = existing.split(MARK)[0].rstrip()
    open(DOC, 'w', encoding='utf-8').write(head + '\n\n' + body)
    print('rewrote docs/host-build-matrix.md (%d source rows, %d header rows)' % (len(sources), len(rows)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
