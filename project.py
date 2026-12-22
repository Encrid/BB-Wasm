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
CACHES = {'ZIG_GLOBAL_CACHE_DIR': 'global', 'ZIG_LOCAL_CACHE_DIR': 'local'}
TEMPS = ('TMP', 'TEMP', 'TMPDIR')
LOCAL = 'toolchain.local.toml'


def children(root):
    with open(root / '.toolchain' / 'toolchain.toml', 'rb') as handle:
        build = tomllib.load(handle)['build']
    cache, temp = root / build['cache'], root / build['folder'] / 'tmp'
    temp.mkdir(parents=True, exist_ok=True)
    found = {name: str(cache / leaf) for name, leaf in CACHES.items()}
    try:
        with open(root / '.toolchain' / 'config' / LOCAL, 'rb') as handle:
            given = tomllib.load(handle).get('build', {}).get('zig_global_cache')
    except (OSError, ValueError, AttributeError):
        given = None
    if isinstance(given, str) and given:
        found['ZIG_GLOBAL_CACHE_DIR'] = str(root / given)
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
