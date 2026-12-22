# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import ast
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

NAMES = ('TMP', 'TEMP', 'TMPDIR', 'ZIG_GLOBAL_CACHE_DIR', 'ZIG_LOCAL_CACHE_DIR')
READER = 'import os, sys; [print(name, os.environ.get(name, "")) for name in sys.argv[1:]]'
CAUGHT ='    found = {name: str(path) for name, path in shared.caches(root).items()}\n'
PROBE = 'import subprocess, sys\nsys.exit(subprocess.run(sys.argv[1:]).returncode)\n'
GLOBAL = re.compile(r'\.global_cache_dir = "((?:[^"\\]|\\.)*)"')
OLD_FOLDER = ("\n\ndef folder():\n    return Path(os.environ.get('MC23T_LOCKS') or "
              "Path(tempfile.gettempdir()) / 'mc23t-locks')\n")
GIT = ['git', '-c', 'user.name=case', '-c', 'user.email=case@example.invalid', '-c', 'commit.gpgsign=false']
SPY = ('import os, runpy, subprocess, sys\n'
       'real = subprocess.run\n'
       'def spy(*given, **named):\n'
       '    [print(name, os.environ.get(name, "")) for name in ("ZIG_GLOBAL_CACHE_DIR", "ZIG_LOCAL_CACHE_DIR")]\n'
       '    return real(*given, **named)\n'
       'subprocess.run = spy\n'
       'sys.argv = sys.argv[1:]\n'
       'runpy.run_path(sys.argv[0], run_name="__main__")\n')


def patched(path, old, new):
    text = path.read_text(encoding='utf-8')
    if old not in text:
        sys.exit('child_env: %s has no %r' % (path.name, old))
    path.write_text(text.replace(old, new, 1), encoding='utf-8', newline='\n')


def left(path, name):
    lines = path.read_text(encoding='utf-8').splitlines(keepends=True)
    for number, line in enumerate(lines):
        key, _, value = line.partition(' = ')
        if key in ('CACHES', 'TEMPS') and name in value:
            kept = ast.literal_eval(value)
            kept = {k: v for k, v in kept.items() if k != name} if isinstance(kept, dict) else tuple(
                n for n in kept if n != name)
            lines[number] = '%s = %r\n' % (key, kept)
            return path.write_text(''.join(lines), encoding='utf-8', newline='\n')
    tools = path.parent / '.toolchain' / 'tools' / 'shared.py'
    if path.name == 'project.py' and tools.is_file():
        return left(tools, name)
    sys.exit('child_env: %s does not set %s' % (path.name, name))


def made(root, home):
    tree, user = home / 'tree', home / 'user'
    user.mkdir(parents=True)
    shutil.copytree(root / '.toolchain' / 'tools', tree / '.toolchain' / 'tools',
                    ignore=shutil.ignore_patterns('__pycache__'))
    shutil.copy(root / '.toolchain' / 'toolchain.toml', tree / '.toolchain' / 'toolchain.toml')
    shutil.copy(root / 'project.py', tree / 'project.py')
    if (root / 'tools' / 'compile_one.py').is_file():
        (tree / 'tools').mkdir()
        shutil.copy(root / 'tools' / 'compile_one.py', tree / 'tools' / 'compile_one.py')
    (home / 'a.c').write_text('int a(void) { return 1; }\n', encoding='utf-8')
    return tree, user


def users(user, only):
    env = {k: v for k, v in os.environ.items() if k not in NAMES + ('MC23T_LOCKS',)}
    folders = {'TMP': user, 'TEMP': user, 'TMPDIR': user, 'ZIG_GLOBAL_CACHE_DIR': user / 'zig-global',
               'ZIG_LOCAL_CACHE_DIR': user / 'zig-local'}
    env.update({name: str(folders[name]) for name in only})
    env.pop('XDG_CACHE_HOME', None)
    env.update(HOME=str(user), USERPROFILE=str(user), LOCALAPPDATA=str(user / 'AppData' / 'Local'))
    return env


def under(text, folder):
    return bool(text) and Path(text).resolve().is_relative_to(folder.resolve())


def files_in(folder):
    return [path for path in folder.rglob('*') if path.is_file()] if folder.is_dir() else []


def through(tree, how, env, grandchild):
    tools = tree / '.toolchain' / 'tools'
    (tools / 'cla.py').write_text(('import shared\n' if how == 'alone' else '') + PROBE, encoding='utf-8', newline='\n')
    command = [sys.executable, str(tools / 'cla.py')] if how == 'alone' else [sys.executable, str(tree / 'project.py'), 'cla']
    return subprocess.run(command + grandchild, env=env, capture_output=True, text=True, errors='replace').stdout


def variables(tree, user, how, name, broken):
    if broken == 'left':
        left(tree / 'project.py', name)
    if broken == 'bare' and how == 'project':
        patched(tree / 'project.py', ', env=env)', ')')
    if broken == 'bare' and how == 'alone':
        patched(tree / '.toolchain' / 'tools' / 'shared.py', '\n    inside()\n', '\n    pass\n')
    asked = NAMES if name == 'all' else (name,)
    out = through(tree, how, users(user, asked), [sys.executable, '-I', '-c', READER, *asked])
    said = dict(line.split(' ', 1) for line in out.splitlines() if ' ' in line)
    wanted = {'ZIG_GLOBAL_CACHE_DIR': tree / 'build' / 'zig-cache' / 'global',
              'ZIG_LOCAL_CACHE_DIR': tree / 'build' / 'zig-cache' / 'local'}
    good = all(under(said.get(n, ''), wanted.get(n, tree / 'build' / 'tmp')) for n in asked)
    label = 'each variable' if name == 'all' else name
    return '%s of a grandchild through %s is in the build tree: %s' % (label, how, 'yes' if good else 'no')


def zig_cache(tree, user, zig, which, broken):
    if broken == 'left':
        left(tree / 'project.py', 'ZIG_%s_CACHE_DIR' % which.upper())
    if which == 'global':
        found = GLOBAL.search(through(tree, 'project', users(user, NAMES), [zig, 'env']))
        good = bool(found) and under(found.group(1).replace('\\\\', '\\'), tree / 'build' / 'zig-cache' / 'global')
    else:
        home = tree.parent
        through(tree, 'project', users(user, NAMES), [zig, 'cc', '-c', str(home / 'a.c'), '-o', str(home / 'a.o')])
        good = bool(files_in(tree / 'build' / 'zig-cache' / 'local')) and not files_in(user / 'zig-local')
    return 'the %s cache of a zig grandchild is in the build tree: %s' % (which, 'yes' if good else 'no')


def compiled(tree, user, zig, broken):
    if broken == 'bare':
        patched(tree / '.toolchain' / 'tools' / 'shared.py', 'def inside(root=HERE):\n',
                'def inside(root=HERE):\n    return None\n')
    env = users(user, NAMES)
    env['PATH'] = str(Path(zig).parent) + os.pathsep + env.get('PATH', '')
    subprocess.run([sys.executable, str(tree / 'tools' / 'compile_one.py'), str(tree.parent / 'a.c')], env=env,
                   capture_output=True)
    good = bool(files_in(tree / 'build' / 'zig-cache' / 'local')) and not files_in(user)
    return 'compile_one keeps its zig cache in the build tree: %s' % ('yes' if good else 'no')


def written(tree, text):
    (tree / '.toolchain' / 'config').mkdir(parents=True, exist_ok=True)
    (tree / '.toolchain' / 'config' / 'toolchain.local.toml').write_text(text, encoding='utf-8', newline='\n')


def caches_seen(tree, out, cwd):
    said = dict(line.split(' ', 1) for line in out.splitlines() if ' ' in line)
    return [(cwd / said[name]) if name in said else None for name in ('ZIG_GLOBAL_CACHE_DIR', 'ZIG_LOCAL_CACHE_DIR')]


def prepared_env(tree, user, root):
    reader = ('import argparse, os, sys; from pathlib import Path; sys.path.insert(0, sys.argv[1]); import build\n'
              'names = ("ZIG_GLOBAL_CACHE_DIR", "ZIG_LOCAL_CACHE_DIR")\n'
              'os.environ.update(dict.fromkeys(names, ""))\n'
              'args = argparse.Namespace(root=Path(sys.argv[2]), target=None, debug=False, out=None, set=[], part=None,\n'
              '                          toolchain=False)\n'
              'try:\n    build.prepared(args)\nexcept SystemExit:\n    pass\n'
              '[print(name, os.environ.get(name, "")) for name in names]')
    return subprocess.run([sys.executable, '-I', '-c', reader, str(tree / '.toolchain' / 'tools'), str(root)],
                          env=users(user, NAMES), cwd=root, capture_output=True, text=True, errors='replace').stdout


def kept_apart(root, tree, user, zig, how, broken):
    folder = tree.parent / 'shared-cache'
    written(tree, '[build]\nzig_global_cache = "%s"\n' % folder.as_posix())
    tools = tree / '.toolchain' / 'tools'
    if broken == 'ignored' and how == 'project':
        patched(tree / 'project.py', CAUGHT, CAUGHT + "    found['ZIG_GLOBAL_CACHE_DIR'] = str(root / 'build' / 'zig-cache' / 'global')\n")
    if broken == 'ignored' and how in ('alone', 'compile_one'):
        patched(tools / 'shared.py', '    given = local(root)\n', '    given = None\n')
    if broken == 'cut' and how == 'build':
        patched(tools / 'build.py', '    os.environ.update(caches_of(config, args.root))\n', '')
    if broken == 'ignored' and how == 'config':
        patched(tools / 'shared.py', "if not path.name.endswith('.local.toml')]", "if True]")
    if how == 'config':
        reader = 'import sys; sys.path.insert(0, sys.argv[1]); import shared; print(sorted(shared.config(shared.HERE, True)["build"]))'
        out = subprocess.run([sys.executable, '-I', '-c', reader, str(tools)], env=users(user, NAMES), capture_output=True,
                             text=True, errors='replace').stdout
        good = 'cache' in out and 'zig_global_cache' not in out
        return 'the configuration of the project leaves out the local file: %s' % ('yes' if good else 'no')
    cwd = tree.parent / 'elsewhere' / 'deep'
    cwd.mkdir(parents=True, exist_ok=True)
    if how == 'build':
        out, cwd = prepared_env(tree, user, root), root
    elif how == 'compile_one':
        env = users(user, NAMES)
        env['PATH'] = str(Path(zig).parent) + os.pathsep + env.get('PATH', '')
        out = subprocess.run([sys.executable, '-I', '-c', SPY, str(tree / 'tools' / 'compile_one.py'), str(tree.parent / 'a.c')],
                             env=env, cwd=cwd, capture_output=True, text=True, errors='replace').stdout
    else:
        reader = 'import os; [print(name, os.environ.get(name, "")) for name in ("ZIG_GLOBAL_CACHE_DIR", "ZIG_LOCAL_CACHE_DIR")]'
        tools.joinpath('cla.py').write_text(('' if how == 'project' else 'import shared\n') + PROBE, encoding='utf-8',
                                            newline='\n')
        command = [sys.executable, str(tree / 'project.py'), 'cla'] if how == 'project' else [sys.executable, str(tools / 'cla.py')]
        out = subprocess.run(command + [sys.executable, '-I', '-c', reader], env=users(user, NAMES), cwd=cwd,
                             capture_output=True, text=True, errors='replace').stdout
    seen = caches_seen(tree, out, cwd)
    made = {'build': folder.is_dir(), 'project': not folder.exists(), 'alone': not folder.exists()}.get(how, True)
    good = made and bool(seen[0]) and seen[0].resolve() == folder.resolve() \
        and bool(seen[1]) and under(str(seen[1]), tree / 'build' / 'zig-cache' / 'local')
    return ('the global zig cache through %s is the folder of the local file, and the local cache stays in the '
            'tree: %s' % (how, 'yes' if good else 'no'))


def bad(tree, user, what):
    given = {'toml': 'C:' + chr(92) + 'zig', 'relative': '../shared-cache', 'file': (tree.parent / 'a.c').as_posix(),
             'empty': '', 'xdg': (user / '.cache' / 'zig').as_posix(), 'xdgset': (user / 'xdg' / 'zig').as_posix(),
             'appdata': (user / 'AppData' / 'Local' / 'zig').as_posix(), 'profile': user.as_posix(),
             'localset': (user / 'local' / 'zig').as_posix(), 'root': (user / '.cache').as_posix(),
             'library': (user / 'Library' / 'Caches' / 'zig').as_posix(), 'appfall': (user / 'AppData' / 'Local' / 'zig').as_posix(),
             'case': (user / '.CACHE' / 'zig').as_posix(), 'nohome': (tree.parent / 'shared-cache').as_posix(), 'made': (tree.parent / 'a.c' / 'cache').as_posix()}
    if what == 'extra':
        return '[build]\nzig_global_cache = "%s"\nother = 1\n' % (tree.parent / 'shared-cache').as_posix()
    if what == 'number':
        return '[build]\nzig_global_cache = 5\n'
    return '[build]\nzig_global_cache = "%s"\n' % given[what]


USER = ('xdg', 'xdgset', 'appdata', 'localset', 'profile', 'root', 'library', 'appfall', 'case')
FOLDED = os.name == 'nt' or sys.platform == 'darwin'
FOLD = "    return text.casefold() if sys.platform == 'darwin' or os.name == 'nt' else text\n"
SET = {'xdgset': ('XDG_CACHE_HOME', 'xdg'), 'localset': ('LOCALAPPDATA', 'local')}
NO_HOME = ('import pathlib\n'
           'def nowhere(cls):\n'
           '    raise RuntimeError("Could not determine home directory.")\n'
           'pathlib.Path.home = classmethod(nowhere)\n')


def fixed(tree, user, what):
    folder = user / 'caches' / 'zig' if what in USER else tree.parent / 'shared-cache'
    return '[build]\nzig_global_cache = "%s"\n' % folder.as_posix()


def refused(tree, user, what, broken):
    written(tree, fixed(tree, user, what) if broken == 'fixed' else bad(tree, user, what))
    tools = tree / '.toolchain' / 'tools'
    if what == 'made':
        reader = ('import argparse, sys; from pathlib import Path; sys.path.insert(0, sys.argv[1]); import build\n'
                  'build.prepared(argparse.Namespace(root=Path(sys.argv[2]), target=None, debug=False, out=None, '
                  'set=[], part=None, toolchain=False))')
        command = [sys.executable, '-I', '-c', reader, str(tools), str(tree)]
    else:
        lost = NO_HOME if what == 'nohome' and broken != 'fixed' else ''
        tools.joinpath('cla.py').write_text(lost + 'import shared\n' + PROBE, encoding='utf-8', newline='\n')
        command = [sys.executable, str(tools / 'cla.py'), sys.executable, '-c', 'pass']
    if broken == 'flipped':
        patched(tools / 'shared.py', FOLD, FOLD.replace('text.casefold() if', 'text if').replace('else text', 'else text.casefold()'))
    env = users(user, NAMES)
    if what in SET:
        env[SET[what][0]] = str(user / SET[what][1])
    if what == 'appfall':
        env.pop('LOCALAPPDATA', None)
    done = subprocess.run(command, env=env, capture_output=True, text=True, errors='replace')
    said = 'the local file %s: %s' % (what, (done.stdout + done.stderr).strip() or 'taken')
    if what != 'case' or broken == 'fixed':
        return said
    kept_out = 'which is the home folder or in a cache folder of the user' in said
    good = kept_out if FOLDED else said.endswith(': taken')
    return '%s\nthe case of the path counts as this system counts it: %s' % (said, 'yes' if good else 'no')


def gitless(tree, user, broken):
    tools = tree / '.toolchain' / 'tools'
    if broken == 'cut':
        patched(tools / 'shared.py', "    if not shutil.which('git'):\n        return False\n", '')
    empty = tree.parent / 'no-programs'
    empty.mkdir(exist_ok=True)
    env = users(user, NAMES)
    env['PATH'] = str(empty)
    reader = 'import sys; sys.path.insert(0, sys.argv[1]); import shared; print(shared.repository(sys.argv[2]))'
    done = subprocess.run([sys.executable, '-I', '-c', reader, str(tools), str(tree)], env=env, capture_output=True,
                          text=True, errors='replace')
    good = done.stdout.strip() == 'False' and not done.stderr.strip()
    return 'a tree with no git program is no repository, with no error: %s' % ('yes' if good else 'no')


def ignored(root, tree, broken):
    text = (root / '.gitignore').read_text(encoding='utf-8')
    if broken == 'cut':
        text = text.replace('/.toolchain/config/*.local.toml\n', '')
    (tree / '.gitignore').write_text(text, encoding='utf-8', newline='\n')
    written(tree, '[build]\nzig_global_cache = "%s"\n' % (tree.parent / 'shared-cache').as_posix())
    subprocess.run(GIT + ['init', '-q'], cwd=tree, check=True, capture_output=True)
    done = subprocess.run(GIT + ['check-ignore', '-q', '.toolchain/config/toolchain.local.toml'], cwd=tree)
    return 'git ignores the local file: %s' % ('yes' if done.returncode == 0 else 'no')


def walked(tree, user, broken):
    tools = tree / '.toolchain' / 'tools'
    if broken == 'cut':
        patched(tools / 'shared.py', "if not (name.endswith('.local.toml') and Path(folder) == root / '.toolchain' / 'config')]",
                'if True]')
    written(tree, '[build]\nzig_global_cache = "%s"\n' % (tree.parent / 'shared-cache').as_posix())
    reader = ('import sys; from pathlib import Path; sys.path.insert(0, sys.argv[1]); import shared; '
              'print("\\n".join(shared.ours(Path(sys.argv[2]))))')
    out = subprocess.run([sys.executable, '-I', '-c', reader, str(tools), str(tree)], env=users(user, NAMES),
                         capture_output=True, text=True, errors='replace').stdout.split()
    good = 'project.py' in out and '.toolchain/config/toolchain.local.toml' not in out
    return 'the walk of a tree with no git leaves out the local file: %s' % ('yes' if good else 'no')


def tracked(root, tree, broken):
    tools = tree / '.toolchain' / 'tools'
    if broken == 'ignored':
        patched(tools / 'layout.py', "LOCAL = '.local.toml'", "LOCAL = '.nothing'")
    local = '.toolchain/config/toolchain.local.toml'
    paths = subprocess.run(['git', 'ls-files'], cwd=root, capture_output=True, text=True).stdout.split()
    reader = ('import sys; from pathlib import Path; sys.path.insert(0, sys.argv[1]); import layout; '
              '[print(line) for line in layout.faults(Path(sys.argv[2]), sys.stdin.read().split())]')
    out = subprocess.run([sys.executable, '-I', '-c', reader, str(tools), str(root)], input=' '.join(paths + [local]),
                         capture_output=True, text=True, errors='replace').stdout
    good = local + ': the settings of one machine: git must ignore this file' in out.splitlines()
    return 'layout refuses a tracked toolchain.local.toml: %s' % ('yes' if good else 'no')


def locks(tree, user, broken):
    if broken == 'temp':
        with open(tree / '.toolchain' / 'tools' / 'locks.py', 'a', encoding='utf-8', newline='\n') as handle:
            handle.write(OLD_FOLDER)
    hooks, other = tree.parent / 'hooks', tree.parent / 'other'
    hooks.mkdir()
    for step in (['init', '-q'], ['add', '-A'], ['-c', 'core.hooksPath=' + str(hooks), 'commit', '-q', '-m', 'case'],
                 ['worktree', 'add', '-q', str(other)]):
        subprocess.run(GIT + step, cwd=tree, check=True, capture_output=True)
    reader = 'import sys; sys.path.insert(0, sys.argv[1]); import shared, locks; print(locks.folder().resolve())'
    seen = [subprocess.run([sys.executable, '-I', '-c', reader, str(place / '.toolchain' / 'tools')],
                           env=users(user, NAMES), capture_output=True, text=True).stdout.strip() for place in (tree, other)]
    good = seen[0] and seen[0] == seen[1] and not under(seen[0], tree / 'build')
    return '2 worktrees of 1 clone share the folder of the locks: %s' % ('yes' if good else 'no')


def answer(root, zig, home, line):
    tree, user = made(root, home)
    kind, *rest = line.split() + ['', '']
    if kind in ('project', 'alone'):
        return variables(tree, user, kind, rest[0], rest[1])
    if kind == 'zig':
        return zig_cache(tree, user, zig, rest[0], rest[1])
    if kind == 'compile_one':
        return compiled(tree, user, zig, rest[0])
    if kind == 'apart':
        return kept_apart(root, tree, user, zig, rest[0], rest[1])
    if kind == 'gitless':
        return gitless(tree, user, rest[0])
    if kind == 'refused':
        return refused(tree, user, rest[0], rest[1])
    if kind == 'ignored':
        return ignored(root, tree, rest[0])
    if kind == 'walked':
        return walked(tree, user, rest[0])
    if kind == 'tracked':
        return tracked(root, tree, rest[0])
    return locks(tree, user, rest[0])


def main():
    root, case, zig = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
    for number, line in enumerate(sys.stdin):
        print('row %d:' % (number + 1), flush=True)
        print(answer(root, zig, case / str(number), line), flush=True)
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()
