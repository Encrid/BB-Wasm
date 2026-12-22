# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import importlib.util
import os
import shutil
import subprocess
import sys
from pathlib import Path

CHILD = 'import tempfile; handle, path = tempfile.mkstemp(); print(path)'


def loaded(root):
    spec = importlib.util.spec_from_file_location('project', root / 'project.py')
    project = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(project)
    return project


def prepared(root, home):
    user, tree = home / 'user', home / 'tree'
    (tree / '.toolchain').mkdir(parents=True)
    user.mkdir(parents=True)
    shutil.copy(root / '.toolchain' / 'toolchain.toml', tree / '.toolchain' / 'toolchain.toml')
    (home / 'a.c').write_text('int a(void) { return 1; }\n', encoding='utf-8')
    names = {'ZIG_GLOBAL_CACHE_DIR': user / 'zig-global', 'ZIG_LOCAL_CACHE_DIR': user / 'zig-local', 'TMP': user,
             'TEMP': user, 'TMPDIR': user}
    return dict(os.environ, **{name: str(path) for name, path in names.items()}), tree


def under(path, folder):
    return path.resolve().is_relative_to(folder.resolve())


def answer(project, zig, home, mode, what):
    env, tree = prepared(Path(sys.argv[1]), home)
    if mode == 'runner':
        saved = dict(os.environ)
        os.environ.clear()
        os.environ.update(env)
        env = project.children(tree)
        os.environ.clear()
        os.environ.update(saved)
    if what == 'zig':
        subprocess.run([zig, 'cc', '-c', str(home / 'a.c'), '-o', str(home / 'a.o')], env=env, capture_output=True)
        mine = [path for path in (tree / 'build' / 'zig-cache').rglob('*') if path.is_file()]
        user = [path for path in (home / 'user').rglob('*') if path.is_file()]
        return 'the cache of a zig child is under the build tree, and none in the folder of the user: %s' % (
            'yes' if mine and not user else 'no')
    written = Path(subprocess.run([sys.executable, '-I', '-c', CHILD], env=env, capture_output=True,
                                  text=True).stdout.strip())
    return 'a temp file of a child is under build/tmp of the tree: %s' % (
        'yes' if under(written, tree / 'build' / 'tmp') else 'no')


def main():
    root, case, zig = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
    project = loaded(root)
    for number, line in enumerate(sys.stdin):
        mode, what = line.split()
        print(answer(project, zig, case / str(number), mode, what))
        print('', flush=True)


if __name__ == '__main__':
    main()
