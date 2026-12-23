# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import contextlib
import io
import re
import subprocess
import sys
from pathlib import Path

# The rule of the heal: for a drawn output of a stand-in zig, zig_built of build.py removes the global cache of the run
# if and only if zig failed with the exact line of a program that its manifest names and that is gone, in that cache.
# Then it says so in 1 line and runs zig 1 more time, never more. Each line of the input names a mode.
# The mode heal-off turns the match off. The rule counts its reach: the heals, and the heals that fail again.
MASK = (1 << 64) - 1
DIGEST = '4bd57cdafe8232e667bd2d1533233802'
KINDS = ('exact', 'other cache', 'short digest', 'object', 'access', 'prefix', 'upper digest', 'success', 'plain')


def drawn(seed):
    state = (seed * 0x9E3779B97F4A7C15) & MASK or 1
    while True:
        state ^= (state << 13) & MASK
        state ^= state >> 7
        state ^= (state << 17) & MASK
        yield state


def spawned(folder, digest=DIGEST, name='maker.exe', why='FileNotFound', before='error: '):
    slash = chr(92)
    return '%sfailed to spawn %s%so%s%s%s%s: %s' % (before, folder, slash, slash, digest, slash, name, why)


def said(kind, cache, other):
    return {'exact': spawned(cache), 'other cache': spawned(other), 'short digest': spawned(cache, DIGEST[1:]),
            'object': spawned(cache, name='maker.obj'), 'access': spawned(cache, why='AccessDenied'),
            'prefix': spawned(cache, before='note: error: '), 'upper digest': spawned(cache, DIGEST.upper()),
            'success': spawned(cache), 'plain': 'error: the build failed'}[kind]


def seeded(build, work, seed):
    draw = drawn(seed)
    kind = KINDS[next(draw) % len(KINDS)]
    case = work / str(seed)
    cache, other = case / 'global', case / 'other'
    for folder in (cache, other):
        (folder / 'h').mkdir(parents=True, exist_ok=True)
        (folder / 'h' / 'manifest').write_text('kept', encoding='utf-8')
    noise = ['info: step %d' % next(draw) for _ in range(next(draw) % 3)]
    first = noise[:1] + [said(kind, cache, other)] + noise[1:]
    again = next(draw) % 2 == 0
    answers = [(0 if kind == 'success' else 1, '\n'.join(first)),
               (0, 'built') if again else (1, spawned(cache))]
    calls = []

    def zig(argv, **given):
        calls.append(argv)
        code, text = answers[min(len(calls), 2) - 1]
        return subprocess.CompletedProcess(argv, code, (text + '\n').encode('utf-8'), None)

    subprocess.run, output, stopped = zig, io.StringIO(), False
    with contextlib.redirect_stdout(output):
        try:
            build.zig_built(['zig', 'build'], str(case), {'ZIG_GLOBAL_CACHE_DIR': str(cache)})
        except SystemExit:
            stopped = True
    heal = kind == 'exact'
    line = 'zig cache had a manifest with no output (%s): removed the cache and built again' % DIGEST
    wanted = {'the cache is removed': heal, 'zig runs 2 times': heal, 'the line is said': heal,
              'the run stops': (heal and not again) or (not heal and kind != 'success')}
    found = {'the cache is removed': not cache.exists(), 'zig runs 2 times': len(calls) == 2,
             'the line is said': line in output.getvalue().split('\n'),
             'the run stops': stopped}
    wrong = [name for name in wanted if wanted[name] != found[name]]
    wrong += ['zig runs %d times' % len(calls)] if len(calls) > 2 else []
    wrong += ['the cache of another folder is gone'] if not other.exists() else []
    return ['%s: %s is %s' % (kind, name, found.get(name, True)) for name in wrong], heal, heal and not again


def main():
    root, seeds, work = Path(sys.argv[1]), [int(one) for one in sys.argv[2].split(',')], Path(sys.argv[3])
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import build
    kept, run = build.POISONED, subprocess.run
    for number, line in enumerate(sys.stdin):
        mode = line.strip()
        print('row %d:' % (number + 1), flush=True)
        build.POISONED = re.compile('(?!)') if mode == 'heal-off' else kept
        failed, heals, stops = 0, 0, 0
        for seed in seeds:
            lines, healed, stopped = seeded(build, work / mode, seed)
            subprocess.run = run
            failed += 1 if lines else 0
            heals, stops = heals + healed, stops + stopped
            for one in lines:
                print('seed %d: %s' % (seed, one))
        print('the heal rule, %s: %d seeds, %d fail, reach: %d heals, %d that fail again' % (
            mode, len(seeds), failed, heals, stops))
        print('row %d done' % (number + 1))
        print('', flush=True)


if __name__ == '__main__':
    main()
