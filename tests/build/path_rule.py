# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import subprocess
import sys
from pathlib import Path

# The rule of the path: for a drawn path that names no file, commits.py --message or --hook stops with 1, says
# "<flag> names no file of a commit message: '<path>'" with the path as given, and writes no Traceback.
# A path is missing, empty, a folder, or missing with odd characters. Each line of the input names a mode.
# The mode file gives a message file in place. The rule counts its reach: the seeds of each kind of path.
MASK = (1 << 64) - 1
ODD = " '\"$&;()[]{}!~^%#@=+," + chr(92)
KINDS = ('missing', 'empty', 'folder', 'odd')


def drawn(seed):
    state = (seed * 0x9E3779B97F4A7C15) & MASK or 1
    while True:
        state ^= (state << 13) & MASK
        state ^= state >> 7
        state ^= (state << 17) & MASK
        yield state


def path_of(draw, case, kind):
    if kind == 'empty':
        return ''
    if kind == 'folder':
        return str(case)
    name = 'none' if kind == 'missing' else ''.join(ODD[next(draw) % len(ODD)] for _ in range(1 + next(draw) % 8))
    return str(case / 'gone') + chr(92) + name


def seeded(root, work, seed, mode):
    draw = drawn(seed)
    flag, kind = ('--message', '--hook')[next(draw) % 2], KINDS[next(draw) % len(KINDS)]
    case = work / str(seed)
    case.mkdir(parents=True, exist_ok=True)
    path = path_of(draw, case, kind)
    if mode == 'file':
        message = case / 'message.txt'
        message.write_text('fix(test): make the change\n', encoding='utf-8', newline='\n')
        path = str(message)
    done = subprocess.run([sys.executable, str(root / '.toolchain' / 'tools' / 'commits.py'), '--root', str(root),
                           flag, path], capture_output=True, text=True, errors='replace')
    said = done.stdout + done.stderr
    wanted = "commits.py: %s names no file of a commit message: '%s'" % (flag, path)
    wrong = ['it ends with %d' % done.returncode] if done.returncode != 1 else []
    wrong += ['it says %r' % said.strip()] if said.strip() != wanted else []
    wrong += ['it writes a Traceback'] if 'Traceback' in said else []
    return ['%s %s %r: %s' % (flag, kind, path, line) for line in wrong], kind


def main():
    root, seeds, work = Path(sys.argv[1]), [int(one) for one in sys.argv[2].split(',')], Path(sys.argv[3])
    for number, line in enumerate(sys.stdin):
        mode = line.strip()
        print('row %d:' % (number + 1), flush=True)
        failed, kinds = 0, dict.fromkeys(KINDS, 0)
        for seed in seeds:
            lines, kind = seeded(root, work / mode, seed, mode)
            failed += 1 if lines else 0
            kinds[kind] += 1
            for one in lines:
                print('seed %d: %s' % (seed, one))
        print('the path rule, %s: %d seeds, %d fail, reach: %s' % (
            mode, len(seeds), failed, ', '.join('%d %s' % (kinds[kind], kind) for kind in KINDS)))
        print('row %d done' % (number + 1))
        print('', flush=True)


if __name__ == '__main__':
    main()
