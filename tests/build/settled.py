# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import os
import pathlib
import shutil
import sys
from pathlib import Path

MASK = (1 << 64) - 1
PLACES = ('src', 'src/x', 'include', 'include/y')


def drawn(seed):
    state = seed or 1
    while True:
        state ^= (state << 13) & MASK
        state ^= state >> 7
        state ^= (state << 17) & MASK
        yield state


def text(draw):
    return bytes(next(draw) % 256 for _ in range(next(draw) % 40))


def first(draw):
    count = 6 + next(draw) % 6
    places = [PLACES[(0, 2, 3)[next(draw) % 3]] for _ in range(4)] + ['src/x', 'include/y']
    places += [PLACES[next(draw) % len(PLACES)] for _ in range(count - 6)]
    files = {'%s/f%d.c' % (place, index): text(draw) for index, place in enumerate(places)}
    return files, {'src/empty'}


def second(draw, files, folders, mode):
    names = sorted(files, key=lambda name: int(name.rsplit('/f', 1)[1][:-2]))
    files = dict(files)
    files[names[0]] = files[names[0]] + b'+'
    del files[names[1]]
    del files[names[2]]
    if mode != 'no-unlink':
        files[names[2] + '/inner.c'] = text(draw)
    files[names[3].rsplit('/', 1)[0] + '/F3.c'] = files.pop(names[3])
    files = {name: data for name, data in files.items() if not name.startswith('src/x/')}
    files['src/x'] = text(draw)
    files['src/new%d.c' % (next(draw) % 100)] = text(draw)
    return files, folders | {'include/void'}


def written(root, files, folders):
    shutil.rmtree(root, ignore_errors=True)
    for top in ('src', 'include'):
        (root / top).mkdir(parents=True)
    for name in folders:
        (root / name).mkdir(parents=True, exist_ok=True)
    for name, data in files.items():
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        (root / name).write_bytes(data)


def settle(rewrite, root, values, mode):
    rewrite.copied(root, rewrite.new_tree(values, 'fail'))
    reader = pathlib.Path.read_bytes
    if mode == 'no-compare':
        pathlib.Path.read_bytes = lambda self: os.urandom(8)
    try:
        rewrite.settled(values, 'fail')
    finally:
        pathlib.Path.read_bytes = reader


def listed(where):
    files = {path.relative_to(where).as_posix(): path.read_bytes() for path in where.rglob('*') if path.is_file()}
    return files, {path.relative_to(where).as_posix() for path in where.rglob('*') if path.is_dir()}


def faults(rewrite, work, seed, mode):
    draw, root, values = drawn(seed), work / 'root', {'build': str(work / 'build')}
    where, fresh = rewrite.tree(values, 'fail'), rewrite.new_tree(values, 'fail')
    files, folders = first(draw)
    written(root, files, folders)
    settle(rewrite, root, values, mode)
    stamps = {name: (os.stat(where / name).st_mtime_ns, os.stat(where / name).st_ino) for name in listed(where)[0]}
    before = listed(where)[0]
    files, folders = second(draw, files, folders, mode)
    written(root, files, folders)
    fresh.mkdir(parents=True)
    (fresh / 'stale.c').write_bytes(b'left by a stop')
    (where / 'src' / 'stray.c').write_bytes(b'left by a stop')
    settle(rewrite, root, values, mode)
    found, found_folders = listed(where)
    wanted = dict(files, **{'c23b_area.c': before.get('c23b_area.c')})
    wanted_folders = {'src', 'include'} | {'/'.join(name.split('/')[:depth]) for name in list(files) + list(folders)
                                           for depth in range(1, name.count('/') + 1)} | set(folders)
    copies = ['%s is missing' % name for name in sorted(wanted) if name not in found]
    copies += ['%s has other bytes' % name for name in sorted(wanted) if name in found and found[name] != wanted[name]]
    copies += ['the folder %s is missing' % name for name in sorted(wanted_folders - found_folders)]
    removed = ['%s is still there' % name for name in sorted(set(found) - set(wanted))]
    removed += ['the folder %s is still there' % name for name in sorted(found_folders - wanted_folders)]
    removed += ['tree.new is still there'] if fresh.exists() else []
    kept = [name for name in sorted(before) if name in wanted and before[name] == wanted[name] and name in found]
    moved = ['%s has a new stamp' % name for name in kept
             if (os.stat(where / name).st_mtime_ns, os.stat(where / name).st_ino) != stamps[name]]
    return {'the copies': copies, 'the removed files': removed, 'the stamps': moved if kept else ['no file is kept']}


def main():
    root, mode = Path(sys.argv[1]), sys.argv[2]
    seeds = [int(one) for one in Path(sys.argv[3]).read_text(encoding='utf-8').split()]
    work = Path(sys.argv[4])
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import rewrite
    if mode == 'no-replace':
        os.replace = lambda old, new: None
    if mode == 'no-unlink':
        pathlib.Path.unlink = lambda self, missing_ok=False: None
    failed = {'the copies': 0, 'the removed files': 0, 'the stamps': 0}
    for seed in seeds:
        shutil.rmtree(work / 'settled', ignore_errors=True)
        try:
            found = faults(rewrite, work / 'settled', seed, mode)
        except OSError as error:
            found = {rule: ['settled stops: %s' % error.strerror] for rule in failed}
        for rule, lines in found.items():
            failed[rule] += 1 if lines else 0
            for line in lines:
                print('seed %d: %s: %s' % (seed, rule, line))
    for rule, count in failed.items():
        print('%s: %d seeds, %d fail' % (rule, len(seeds), count))


if __name__ == '__main__':
    main()
