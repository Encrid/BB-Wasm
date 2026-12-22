# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""Checks the files of the twin suite against twin.sha256, the same bytes in BB-Native and in BB-Wasm."""
import hashlib
import sys
from pathlib import Path

LOCK = 'tests/twin/twin.sha256'
GLOBS = ['tests/twin/**/*', 'tests/cases/twin.toml', 'tests/modules/twin*.c', 'tests/modules/twin*.h',
         'tests/modules/game.h']


def files(root):
    found = {path for pattern in GLOBS for path in root.glob(pattern) if path.is_file()}
    return sorted(path.relative_to(root).as_posix() for path in found if path.relative_to(root).as_posix() != LOCK)


def digest(root, name, changed):
    data = (root / name).read_bytes() + (b'\n' if name == changed else b'')
    return hashlib.sha256(data).hexdigest()


def main(argv):
    root = Path(argv[1])
    changed = argv[2] if len(argv) > 2 else ''
    now = ''.join('%s  %s\n' % (digest(root, name, changed), name) for name in files(root))
    if changed == '--write':
        (root / LOCK).write_text(now, newline='\n')
        return 0
    kept = (root / LOCK).read_text().splitlines(keepends=True)
    differ = sorted({line.split()[1] for line in set(now.splitlines(keepends=True)) ^ set(kept)})
    for name in differ:
        print('%s: the bytes differ from the lock' % name)
    if not differ:
        print('the twin files match the lock')
    return 1 if differ else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
