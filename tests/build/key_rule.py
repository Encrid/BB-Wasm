# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import concurrent.futures
import os
import random
import re
import shutil
import subprocess
import sys
from pathlib import Path

# The rule of the key of a tree. For drawn pairs of dump commands, the compiler is the oracle: zig cc -E of the
# 2 commands, with the line markers that the tree reads. kept_tree of rewrite.py keeps the tree of the first job, and
# serves the second job: the rule cuts only the dump, which gives the oracle text. The safety claim: the tree that
# kept_tree serves for the second job has the text of the second job. A tree that is dumped again for the same text
# is a cost, not a fault: the rule counts it.
# kept_tree also keeps 2 promises of rewrite.py.md. It serves the kept tree when only a -D or -U that no file names,
# a -D that no paste can make, a flag of the code only, a -fPIC flag whose macro no file names, the order of folders
# with no name of 2 files, a new folder with no clash, or a file that no job reads changes. It dumps again when
# rewrite.py changes.
# Each pair changes 1 thing, of 1 kind. A kind with 2 edges draws each edge: a change that the text shows, and a
# change that it does not. The rule counts its reach: for each kind, the pairs with the same and with other text.
# Each edge that names a text must reach it.
# Each line of the input names a mode. kept runs rewrite.py as it is. Each other mode cuts 1 part:
# folders keeps no folder, own reads no rewrite.py, macro does not see an #include of a macro, twice never finds
# 2 files of 1 name, defines counts each -D, pastes sees no paste, first takes only the first file of a name,
# reached reads no included file, counted counts each flag, prefix gives no key the mark of UNSCANNED, again lets
# kept_tree serve a key of UNSCANNED, probed looks for no name of __has_include, next does not follow #include_next,
# pic never counts a flag of MACROS, and spelled sees no %:include and no #include that a backslash splits.
MACRO_NAMES = ('M1', 'M2', 'M3')
UNUSED = ('U0', 'U1', 'U2')
CODE = ('-fvisibility=hidden', '-falign-functions=16', '-falign-loops=16')
PIC = ('-fPIC', '-fpic', '-fPIE', '-fpie')
TARGET = ['-target', 'x86_64-linux-gnu']
# This target makes no code that is independent of its place unless a flag asks for it, so __PIC__ comes from -fPIC.
FREE = ['-target', 'x86_64-freestanding']
BUILT_IN = re.compile(r'# [0-9]+ "<(built-in|command line)>"')
# Each kind with its edges. An edge names the text that it must reach, and the promise that it holds, if any.
KINDS = {
    'define': {'same': ('same', 'share'), 'other': ('other', None)},
    'undef': {'same': ('same', 'share'), 'other': ('other', None)},
    'paste': {'same': ('same', 'share'), 'other': ('other', None)},
    'order': {'same': ('same', 'share'), 'other': ('other', None), 'category': ('other', None)},
    'header': {'same': ('same', 'share'), 'other': ('other', None), 'second': ('same', None)},
    'system': {'same': ('same', None), 'other': ('other', None)},
    'code': {'same': ('same', 'share')},
    'pic': {'same': ('same', 'share'), 'named': ('other', None)},
    'probe': {'same': ('same', 'share'), 'has': ('other', None), 'next': ('other', None), 'created': ('other', None),
              'nextname': ('other', None)},
    'quote': {'same': ('same', None), 'other': ('other', None)},
    'folder': {'same': ('same', 'share'), 'other': ('other', None)},
    'forced': {'other': ('other', None)},
    'macro': {'other': ('other', None)},
    'spelled': {'digraph': ('other', None), 'spliced': ('other', None)},
    'own': {'same': ('same', 'split')},
    'mixed': {'any': (None, None)},
}


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding='utf-8')


def header(draw, name, others, pastes):
    lines = ['#pragma once', 'int %s_here;' % name[:-2]]
    for at in range(draw.randint(1, 3)):
        pick = draw.randrange(4)
        tag = '%s_%d' % (name[:-2], at)
        if pick == 0 and others:
            lines.append(('#include "%s"' if draw.random() < 0.5 else '#include <%s>') % draw.choice(others))
        elif pick == 1:
            lines += ['#ifdef %s' % draw.choice(MACRO_NAMES), 'int v_%s;' % tag, '#endif']
        elif pick == 2 and pastes:
            lines += ['#define MAKE_%s(x) x##_TAIL' % tag, 'int p_%s = MAKE_%s(P);' % (tag, tag)]
        else:
            lines.append('int plain_%s;' % tag)
    return '\n'.join(lines) + '\n'


def drawn(draw, home, kind, edge):
    shutil.rmtree(home, ignore_errors=True)
    pastes = not (kind == 'paste' and edge == 'same')
    # A drawn clash would void the promise of a kind that changes the folders, so those kinds draw none.
    folders = ('order', 'header', 'probe', 'folder')
    clash = kind in ('order', 'header') and edge != 'same' or draw.random() < 0.2 and kind not in folders
    write(home / 'inc' / 'h0.h', header(draw, 'h0.h', ['h1.h'], pastes) + 'int h0_inc;\n')
    if clash:
        write(home / 'alt' / 'h0.h', header(draw, 'h0.h', ['h1.h'], pastes) + 'int h0_alt;\n')
    for name in ('h1.h', 'h2.h'):
        write(home / draw.choice(('inc', 'alt')) / name, header(draw, name, ['h2.h'] if name == 'h1.h' else [], pastes))
    write(home / 'sys' / 'orphan.h', 'int orphan;\n')
    write(home / 'sys' / 's0.h', 'int s0_sys;\n')
    write(home / 'forced.h', 'int forced;\n')
    write(home / 'quo' / 'q.h', 'int q_quo;\n')
    write(home / 'inc' / 'q.h', 'int q_inc;\n')
    if not (kind == 'probe' and edge == 'created'):
        write(home / 'extra' / 'p.h', 'int p_extra;\n')
    write(home / 'extra' / 'n.h', 'int n_extra;\n')
    if kind == 'folder' and edge == 'other':
        write(home / 'new' / 'h1.h', 'int h1_new;\n')
    write(home / 'new' / 'other.h', 'int other_new;\n')
    write(home / 'inc' / 'named.h', 'int named;\n')
    source = ['#include "h0.h"', '#include <h1.h>', '#ifdef M0', 'int m0;', '#endif']
    if kind == 'system':
        write(home / 'inc' / 's0.h', 'int s0_inc;\n')
        source.append('#include <s0.h>')
    if kind == 'paste' and edge == 'other':
        source += ['#define MAKE_S(x) x##_TAIL', 'int k = MAKE_S(K);']
    if kind == 'pic' and edge == 'named':
        source += ['#ifdef __PIC__', 'int pic = __PIC__;', '#endif', '#ifdef __PIE__', 'int pie = __PIE__;', '#endif']
    if kind == 'probe' and edge in ('has', 'created'):
        source += ['#if __has_include(<p.h>)', 'int has;', '#endif']
    if kind == 'probe' and edge == 'next':
        write(home / 'inc' / 'n.h', '#include_next <n.h>\nint n_inc;\n')
        write(home / 'alt' / 'n.h', 'int n_alt;\n')
        source.append('#include <n.h>')
    if kind == 'probe' and edge == 'nextname':
        write(home / 'inc' / 'w.h', '#include_next <x.h>\nint w_inc;\n')
        write(home / 'alt' / 'x.h', 'int x_alt;\n')
        source.append('#include <w.h>')
    if kind == 'quote' and edge == 'other':
        source.append('#include "q.h"')
    if kind == 'macro':
        source += ['#define NAMED "named.h"', '#include NAMED']
    if kind == 'spelled':
        write(home / 'inc' / 'd.h', 'int d_inc;\n')
        source.append('%:include <d.h>' if edge == 'digraph' else '#inc\\\nlude <d.h>')
    write(home / 'src' / 's.c', '\n'.join(source) + '\n')


def command(draw, kind, edge):
    line = ['cc'] + (FREE if kind == 'pic' else TARGET)
    if kind == 'system':
        line += ['-isystem', 'sys']
    line += ['-Iinc', '-Ialt']
    if kind == 'probe' and edge == 'created':
        line.append('-Iextra')
    if kind != 'system' and draw.random() < 0.5:
        line += ['-isystem', 'sys']
    if kind == 'probe' and draw.random() < 0.5:
        line.append('-Inew')
    line += ['-D%s=%d' % (one, draw.randint(1, 3)) for one in MACRO_NAMES + UNUSED if draw.random() < 0.4]
    if kind == 'undef':
        line.append('-DM0=1')
    if draw.random() < 0.3:
        line.append('-DK_TAIL=1' if kind != 'paste' else '-DP_TAIL=1')
    if kind != 'code' and draw.random() < 0.4:
        line.append(draw.choice(CODE))
    return line + ['-fsyntax-only', '-o', 'out.dump', 'src/s.c']


def added(line, *flags):
    at = line.index('-fsyntax-only')
    return line[:at] + list(flags) + line[at:]


def changed(draw, home, kind, edge, line):
    if kind == 'define':
        return added(line, '-D%s=7' % ('M0' if edge == 'other' else draw.choice(UNUSED) + 'x')), None
    if kind == 'undef':
        return added(line, '-U%s' % ('M0' if edge == 'other' else draw.choice(UNUSED) + 'x')), None
    if kind == 'paste':
        return added([one for one in line if not one.startswith('-DK_TAIL')], '-DK_TAIL=7'), None
    if kind == 'order' and edge == 'category':
        at = line.index('-Iinc')
        return line[:at] + ['-isystem', 'inc'] + line[at + 1:], None
    if kind == 'order':
        at = line.index('-Iinc')
        return line[:at] + ['-Ialt', '-Iinc'] + line[at + 2:], None
    if kind == 'header':
        return line, {'same': 'sys/orphan.h', 'other': 'inc/h0.h', 'second': 'alt/h0.h'}[edge]
    if kind == 'system':
        return line, 'inc/s0.h' if edge == 'other' else 'sys/s0.h'
    if kind == 'code':
        return added([one for one in line if not one.startswith(CODE)], draw.choice(CODE)), None
    if kind == 'pic':
        return added(line, draw.choice(PIC)), None
    if kind == 'probe' and edge in ('created', 'nextname'):
        return line, 'extra/p.h' if edge == 'created' else 'alt/x.h'
    if kind == 'probe':
        at = line.index('-Iinc')
        return line[:at + 1] + ['-Iextra'] + line[at + 1:], None
    if kind == 'quote':
        at = line.index('-Iinc')
        return line[:at] + ['-iquote', 'quo'] + line[at:], None
    if kind == 'folder':
        at = line.index('-Iinc')
        return line[:at] + ['-Inew'] + line[at:], 'new/other.h' if edge == 'same' else None
    if kind == 'forced':
        return added(line, '-include', 'forced.h'), None
    if kind == 'macro':
        return line, 'inc/named.h'
    if kind == 'spelled':
        return line, 'inc/d.h'
    return line, None


class Blind(dict):
    def __setitem__(self, key, value):
        super().__setitem__(key, False if isinstance(key, tuple) and key[0] == 'twice' else value)


def keyed(rewrite, home, line, own, mode):
    kept = rewrite.OWN
    if mode != 'own':
        rewrite.OWN = own
    try:
        return rewrite.key_of(home, line, Blind() if mode == 'twice' else {})
    finally:
        rewrite.OWN = kept


def served(rewrite, home, key, line, text, dumps):
    # kept_tree dumps through dumped, which the rule cuts: it gives the oracle text of the job.
    rewrite.dumped = lambda command, root: dumps.append(command) or {'text': text}
    return rewrite.kept_tree(home, home / 'trees', key, line)['text']


def oracle(zig, home, line):
    at = line.index('-o')
    argv = [zig, 'cc'] + [one for one in line[1:at] if one != '-fsyntax-only'] + ['-E', line[-1]]
    done = subprocess.run(argv, cwd=home, capture_output=True, text=True)
    if done.returncode != 0:
        return 'error: ' + done.stderr
    # The tree reads the markers of the files, and not those of the built-in macros or of the command line, whose
    # lines move with a flag such as -fPIC.
    return ''.join(one for one in done.stdout.splitlines(keepends=True) if not BUILT_IN.match(one))


def texts(zig, jobs, memo):
    todo = [(name, home, line) for name, home, line in jobs if name not in memo]
    with concurrent.futures.ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        for name, text in zip([one[0] for one in todo], pool.map(lambda job: oracle(zig, job[1], job[2]), todo)):
            memo[name] = text
    return [memo[name] for name, _, _ in jobs]


def checked(rewrite, zig, seed, work, mode, reach, memo):
    draw = random.Random(seed)
    pairs = []
    for kind, edges in KINDS.items():
        for edge in edges:
            home = work / str(seed) / ('%s-%s' % (kind, edge))
            drawn(draw, home, kind, edge)
            line = command(draw, kind, edge)
            before = keyed(rewrite, home, line, b'rewrite.py', mode)
            pairs.append({'kind': kind, 'edge': edge, 'home': home, 'line': line, 'before': before})
    firsts = texts(zig, [((seed, one['kind'], one['edge'], 0, tuple(one['line'])), one['home'], one['line'])
                         for one in pairs], memo)
    for one, text in zip(pairs, firsts):
        kind, edge, home = one['kind'], one['edge'], one['home']
        served(rewrite, home, one['before'], one['line'], text, [])
        own, after = b'rewrite.py', one['line']
        steps = [kind] if kind != 'mixed' else draw.sample(('define', 'code', 'own', 'header', 'order'), draw.randint(1, 3))
        for step in steps:
            if step == 'own':
                own = b'another rewrite.py'
                continue
            after, path = changed(draw, home, step, 'other' if kind == 'mixed' else edge, after)
            if path:
                write(home / path, ((home / path).read_text(encoding='utf-8') if (home / path).is_file() else '')
                      + 'int edited;\n')
        one.update(text=text, after=after, own=own, then=keyed(rewrite, home, after, own, mode))
    seconds = texts(zig, [((seed, one['kind'], one['edge'], 1, tuple(one['after'])), one['home'], one['after'])
                          for one in pairs], memo)
    failed = []
    for one, text in zip(pairs, seconds):
        kind, edge = one['kind'], one['edge']
        want, promise = KINDS[kind][edge]
        dumps = []
        tree = served(rewrite, one['home'], one['then'], one['after'], text, dumps)
        same_text = one['text'] == text
        found = reach[kind]
        found['same' if same_text else 'other'] += 1
        found['over'] += bool(dumps) and same_text
        if want is None or want == ('same' if same_text else 'other'):
            found['edges'].add(edge)
        where = 'seed %d: %s %s, for %s' % (seed, kind, edge, ' '.join(one['after']))
        if text.startswith('error: ') or one['text'].startswith('error: '):
            failed.append(('error', '%s: zig cc -E failed: %s' % (where, (text if text.startswith('error') else one['text'])[:200])))
        elif tree != text:
            failed.append(('text', '%s: kept_tree serves the tree of another text' % where))
        elif promise == 'share' and dumps:
            failed.append(('promise', '%s: kept_tree dumps again, where rewrite.py.md promises the kept tree' % where))
        elif promise == 'split' and not dumps:
            failed.append(('promise', '%s: kept_tree serves the kept tree, where rewrite.py.md promises a dump' % where))
    return failed


def cut(rewrite, mode):
    if mode == 'folders':
        rewrite.FOLDERS = ()
    if mode == 'macro':
        rewrite.INCLUDE = re.compile(rb'^[ \t]*(?:#|%:)[ \t]*include(?:_next)?\b[ \t]*([<"])([^>"\n]+)[>"]', re.M)
    if mode == 'defines':
        rewrite.used = lambda flag, files, memo: True
    if mode == 'pastes':
        rewrite.pastes = lambda text: (set(), set())
    if mode == 'first':
        every = rewrite.located_in
        rewrite.located_in = lambda name, places, memo: every(name, places, memo)[:1]
    if mode == 'reached':
        rewrite.reached = lambda source, dirs, memo: {source}
    if mode == 'counted':
        rewrite.counted = lambda flag, files, memo: True
    if mode == 'prefix':
        key_of, mark = rewrite.key_of, rewrite.UNSCANNED
        rewrite.key_of = lambda root, command, memo: key_of(root, command, memo).replace(mark, '', 1)
    if mode == 'again':
        kept_tree, mark = rewrite.kept_tree, rewrite.UNSCANNED
        rewrite.kept_tree = lambda root, folder, key, command: kept_tree(root, folder, key.replace(mark, 'x', 1), command)
    if mode == 'probed':
        rewrite.PROBED = re.compile(rb'(?!)')
    if mode == 'next':
        rewrite.INCLUDE = re.compile(rb'^[ \t]*(?:#|%:)[ \t]*include\b[ \t]*(?:([<"])([^>"\n]+)[>"])?', re.M)
    if mode == 'pic':
        rewrite.MACROS = {flag: () for flag in rewrite.MACROS}
    if mode == 'spelled':
        rewrite.INCLUDE = re.compile(rb'^[ \t]*#[ \t]*include(?:_next)?\b[ \t]*(?:([<"])([^>"\n]+)[>"])?', re.M)
        rewrite.SPLICE = re.compile(rb'(?!)')


def main():
    root, zig, work = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[4])
    # The seeds are a file of 1 seed on each line, as {seeds} gives, or a list with commas.
    given = Path(sys.argv[3])
    seeds = [int(one) for one in (given.read_text(encoding='utf-8').split() if given.is_file() else sys.argv[3].split(','))]
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    os.environ['MC23T_LOCKS'] = str(work / 'locks')
    memo = {}
    for number, line in enumerate(sys.stdin):
        mode = line.strip()
        print('row %d:' % (number + 1), flush=True)
        sys.modules.pop('rewrite', None)
        import rewrite
        # The dump is cut, so kept_tree needs no slot of the dumps of this machine.
        rewrite.SLOTS[0] = 64
        cut(rewrite, mode)
        reach = {kind: {'same': 0, 'other': 0, 'over': 0, 'edges': set()} for kind in KINDS}
        failed, failing = [], 0
        for seed in seeds:
            found = checked(rewrite, zig, seed, work / 'keys' / mode, mode, reach, memo)
            failed, failing = failed + found, failing + bool(found)
        for _, one in failed[:3]:
            print(one)
        pairs = sum(found['same'] + found['other'] for found in reach.values())
        counts = {kind: sum(1 for one, _ in failed if one == kind) for kind in ('text', 'promise', 'error')}
        print('the key rule, %s: %d seeds, %d pairs, %d fail in %d seeds: %d trees of another text, %d broken '
              'promises, %d errors of zig' % (mode, len(seeds), pairs, len(failed), failing, counts['text'],
                                             counts['promise'], counts['error']))
        print('reach: ' + ', '.join('%s %d same %d other %d over' % (kind, found['same'], found['other'], found['over'])
                                     for kind, found in reach.items()))
        edges = all(found['edges'] == set(KINDS[kind]) for kind, found in reach.items())
        print('the key rule, %s: each kind reaches its edges: %s' % (mode, 'yes' if edges else 'no'))
        print('the key rule, %s: fails in at least 1 pair: %s' % (mode, 'yes' if failed else 'no'))
        print('the key rule, %s: fails through another text: %s' % (mode, 'yes' if counts['text'] else 'no'))
        print('the key rule, %s: breaks a promise: %s' % (mode, 'yes' if counts['promise'] else 'no'))
        print('row %d done' % (number + 1))
        print('', flush=True)


if __name__ == '__main__':
    main()
