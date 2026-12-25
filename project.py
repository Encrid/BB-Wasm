# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import os
import subprocess
import sys
import tomllib
from pathlib import Path

COMMANDS = {'fetch': ['fetch.py'], 'build': ['build.py'], 'pack': ['build.py', '--pack'], 'join': ['build.py', '--join'],
            'test': ['test.py'], 'check': ['check.py'], 'clean': ['clean.py'], 'distclean': ['clean.py', '--all'],
            'cla': ['cla.py']}
TEMPS = ('TMP', 'TEMP', 'TMPDIR')


def children(root):
    with open(root / '.toolchain' / 'toolchain.toml', 'rb') as handle:
        build = tomllib.load(handle)['build']
    temp = root / build['folder'] / 'tmp'
    temp.mkdir(parents=True, exist_ok=True)
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import shared
    found = {name: str(path) for name, path in shared.caches(root).items()}
    return dict(os.environ, **found, **{name: str(temp) for name in TEMPS})


def main():
    command = sys.argv[1] if len(sys.argv) > 1 else ''
    if command not in COMMANDS:
        sys.exit('project.py: name a command: ' + ' '.join(COMMANDS))
    tool, *first = COMMANDS[command]
    root = Path(__file__).resolve().parent
    toolchain = root / '.toolchain' / 'tools'
    env = os.environ if command in ('clean', 'distclean') else children(root)
    sys.exit(subprocess.run([sys.executable, str(toolchain / tool)] + first + sys.argv[2:], env=env).returncode)


if __name__ == '__main__':
    main()
