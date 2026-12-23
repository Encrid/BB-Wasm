# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""Checks the files of the twin suite against twin.sha256, the same bytes in BB-Native and in BB-Wasm.

python tests/twin/lock.py <root>                checks the files against the lock.
python tests/twin/lock.py <root> --write        writes the lock.
python tests/twin/lock.py <root> <file>         checks with one byte added to the file: the false variant.
python tests/twin/lock.py <root> .toolchain/config/sources.toml:bridge@<target>
    checks with one digit of the bridge_sha256 of the target changed: the false variant of the pin.
    A target that .toolchain/config/targets.toml lacks is refused, with status 2.
python tests/twin/lock.py <root> --other <repo> <branch>
    compares the lock with the lock of the other backend at its dev, then at the branch of the same name.

The lock holds the twin files, .toolchain/runtime/rows.h, which the twin programs include, and
include/bridge_check.h, the list of the checks that both backends name in the same words.
The twin files also include bridge.h, bridge_abi.h, bridge_schema.h and bridge_backend.h from the release of
Bridge. The lock holds the Bridge pin: the url of the source "bridge" in .toolchain/config/sources.toml, and
the bridge_sha256 of each target in .toolchain/config/targets.toml. A tag can move, so the url alone is not
the pin. A url or a sha256 changed on one side fails the lock.
It does not hold include/bridge_module.h: each backend has its own, by design, and the twin modules reach
the API only through it.
"""
import hashlib
import sys
import tomllib
import urllib.request
from pathlib import Path

LOCK = 'tests/twin/twin.sha256'
SUITE = 1
GLOBS = ['tests/twin/**/*', 'tests/cases/twin.toml', 'tests/modules/twin*.c', 'tests/modules/twin*.h',
         'tests/modules/game.h', 'tests/cut.py', '.toolchain/runtime/rows.h',
         'include/bridge_check.h']
SOURCES = '.toolchain/config/sources.toml'
TARGETS = '.toolchain/config/targets.toml'
PIN = SOURCES + ':bridge'


def files(root):
    found = {path for pattern in GLOBS for path in root.glob(pattern)
             if path.is_file() and '__pycache__' not in path.parts}
    names = {path.relative_to(root).as_posix() for path in found} - {LOCK}
    return sorted(names | {PIN})


def pin(root, moved=''):
    """Gives the url of the source "bridge" and the bridge_sha256 of each target: the release that the twin
    files include. The sha256 of the target moved has its last digit changed."""
    sources = tomllib.loads((root / SOURCES).read_text())['source']
    text = ''.join(source['url'] for source in sources if source['name'] == 'bridge') + '\n'
    targets = tomllib.loads((root / TARGETS).read_text())['targets']
    for target in sorted(targets):
        sha = targets[target]['bridge_sha256']
        if target == moved:
            sha = sha[:-1] + ('1' if sha[-1] == '0' else '0')
        text += '%s %s\n' % (target, sha)
    return text.encode()


def digest(root, name, changed):
    moved = changed[len(PIN) + 1:] if changed.startswith(PIN + '@') else ''
    data = pin(root, moved) if name == PIN else (root / name).read_bytes()
    data += b'\n' if name == changed else b''
    return hashlib.sha256(data).hexdigest()


def fetched(repo, branch):
    """Gives the bytes of the lock of the other repo at the branch, or None when it has none."""
    url = 'https://raw.githubusercontent.com/%s/%s/%s' % (repo, branch, LOCK)
    try:
        with urllib.request.urlopen(url, timeout=30) as answer:
            return answer.read()
    except OSError:
        return None


def other(root, repo, branch):
    """Compares the lock with the lock of the other repo at dev, then at the branch of the same name."""
    mine = (root / LOCK).read_bytes()
    named = hashlib.sha256(mine).hexdigest()
    for at in dict.fromkeys(['dev', branch]):
        if not at:
            print('no branch given: the lock is compared with %s at dev only' % repo)
            continue
        theirs = fetched(repo, at)
        if theirs is None:
            print('%s at %s has no twin lock' % (repo, at))
            continue
        their = hashlib.sha256(theirs).hexdigest()
        if theirs == mine:
            print('the twin lock %s matches %s at %s' % (named, repo, at))
            return 0
        print('the twin lock %s differs from the lock %s of %s at %s' % (named, their, repo, at))
    return 1


def main(argv):
    root = Path(argv[1])
    changed = argv[2] if len(argv) > 2 else ''
    if changed == '--other':
        return other(root, argv[3], argv[4] if len(argv) > 4 else '')
    moved = changed[len(PIN) + 1:] if changed.startswith(PIN + '@') else ''
    if changed.startswith(PIN + '@') and moved not in tomllib.loads((root / TARGETS).read_text())['targets']:
        print('lock.py: %s has no target %r' % (TARGETS, moved))
        return 2
    now = 'suite %d\n' % SUITE + ''.join('%s  %s\n' % (digest(root, name, changed), name) for name in files(root))
    if changed == '--write':
        (root / LOCK).write_text(now, newline='\n')
        return 0
    kept = (root / LOCK).read_text().splitlines(keepends=True)
    differ = sorted({'the suite version' if line.startswith('suite ') else line.rsplit(None, 1)[-1]
                     for line in set(now.splitlines(keepends=True)) ^ set(kept)})
    for name in differ:
        print('%s: the bytes differ from the lock' % name)
    if not differ:
        print('the twin files match the lock')
    return 1 if differ else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
