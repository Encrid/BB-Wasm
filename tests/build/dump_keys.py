# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import contextlib
import io
import os
import subprocess
import sys
import threading
import time
from pathlib import Path

STUB = '''import os, sys, uuid
os.makedirs(os.environ['STUB_COUNT'], exist_ok=True)
with open(os.path.join(os.environ['STUB_COUNT'], uuid.uuid4().hex), 'x', encoding='utf-8') as out:
    out.write(sys.argv[-1])
if os.environ.get('STUB_MODE') != 'empty':
    print('{"id": "0x1", "kind": "TranslationUnitDecl", "inner": []}')
'''
SOURCE = '#include "a.h"\nint one(void) { return A_VALUE; }\n'
PASTED = '#define MADE(x) x##_SUFFIX\nint made(void) { return MADE(X); }\n'


def prepared(home):
    (home / 'inc').mkdir(parents=True)
    (home / 'src').mkdir()
    (home / 'inc' / 'a.h').write_text('#define A_VALUE 1\n', encoding='utf-8')
    (home / 'src' / 'a.c').write_text(SOURCE, encoding='utf-8')
    (home / 'src' / 'p.c').write_text(PASTED, encoding='utf-8')
    (home / 'stub.py').write_text(STUB, encoding='utf-8')
    os.environ.update(STUB_COUNT=str(home / 'calls'), MC23T_LOCKS=str(home / 'locks'))
    os.environ.pop('STUB_MODE', None)


def command(home, source, define):
    return [sys.executable, str(home / 'stub.py'), '-I' + (home / 'inc').as_posix(), define, '-fsyntax-only',
            '-o', 'build/obj/%s.dump' % define[2:], source]


def made(rewrite, home, jobs):
    with contextlib.redirect_stdout(io.StringIO()):
        rewrite.dumps(home, jobs, 2, home / 'build' / 'trees', lambda root, path, tree: tree)
    count = home / 'calls'
    return len(list(count.iterdir())) if count.is_dir() else 0


def variants(rewrite, home, broken):
    if broken:
        rewrite.used = lambda flag, files, memo: True
    jobs = [('src/a.c', command(home, 'src/a.c', '-DONE_VARIANT')), ('src/a.c', command(home, 'src/a.c', '-DTWO_VARIANT'))]
    return '2 variants of 1 source make 1 tree: %s' % ('yes' if made(rewrite, home, jobs) == 1 else 'no')


def pasted(rewrite, home, broken):
    if broken:
        rewrite.pastes = lambda text: (set(), set())
    jobs = [('src/p.c', command(home, 'src/p.c', '-DX_SUFFIX=1')), ('src/p.c', command(home, 'src/p.c', '-DX_SUFFIX=2'))]
    return 'a macro that ## can make keeps a tree for each value: %s' % ('yes' if made(rewrite, home, jobs) == 2 else 'no')


def header(rewrite, home, broken):
    if broken:
        rewrite.reached = lambda source, dirs, memo: {source}
    jobs = [('src/a.c', command(home, 'src/a.c', '-DONE'))]
    made(rewrite, home, jobs)
    (home / 'inc' / 'a.h').write_text('#define A_VALUE 2\n', encoding='utf-8')
    return 'a changed header makes a new tree: %s' % ('yes' if made(rewrite, home, jobs) == 2 else 'no')


def again(rewrite, home, broken):
    if broken:
        rewrite.kept_tree = lambda root, folder, key, line: rewrite.dumped(line, root)
    jobs = [('src/a.c', command(home, 'src/a.c', '-DONE'))]
    made(rewrite, home, jobs)
    return 'a second run with no change dumps nothing: %s' % ('yes' if made(rewrite, home, jobs) == 1 else 'no')


def reversed_order(rewrite, home, broken):
    if broken:
        rewrite.ambiguous = lambda source, dirs, memo: False
    for name in ('one', 'two'):
        (home / name).mkdir()
        (home / name / 'h.h').write_text('#define H_VALUE %d\n' % len(name), encoding='utf-8')
    (home / 'src' / 's.c').write_text('#include <h.h>\nint s(void) { return H_VALUE; }\n', encoding='utf-8')

    def key(first, second):
        return rewrite.key_of(home, [sys.executable, '-I' + (home / first).as_posix(), '-I' + (home / second).as_posix(),
                                     '-fsyntax-only', '-o', 'build/obj/s.dump', 'src/s.c'], {})
    differ = key('one', 'two') != key('two', 'one')
    (home / 'two' / 'h.h').unlink()
    same = key('one', 'two') == key('two', 'one')
    return '2 orders of folders with 2 files of 1 name make 2 keys: %s\n2 orders of folders with 1 file of each name make 1 key: %s' % (
        'yes' if differ else 'no', 'yes' if same else 'no')


def empty(rewrite, home, broken):
    if not broken:
        os.environ['STUB_MODE'] = 'empty'
    try:
        made(rewrite, home, [('src/a.c', command(home, 'src/a.c', '-DONE'))])
    except SystemExit as stop:
        bad = list((home / 'build' / 'obj').glob('*.bad'))
        told = '\n'.join(line for line in str(stop).splitlines() if line.strip())
        return '%s\nthe output is kept: %s' % (told, 'yes' if bad else 'no')
    return 'the tree is read'


def waits(rewrite, home, broken):
    helper = subprocess.Popen([sys.executable, str(Path(rewrite.__file__).parent / 'locks.py'), str(home / 'locks'), '60',
                               'other' if broken else 'dumps.0'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
    helper.stdout.readline()
    said = io.StringIO()

    def run():
        with contextlib.redirect_stdout(said):
            rewrite.dumps(home, [('src/a.c', command(home, 'src/a.c', '-DONE'))], 1, home / 'build' / 'trees',
                          lambda root, path, tree: tree)
    thread = threading.Thread(target=run)
    thread.start()
    start = time.monotonic()
    while thread.is_alive() and 'waits for' not in said.getvalue() and time.monotonic() - start < 30:
        time.sleep(0.05)
    helper.stdin.close()
    helper.wait()
    thread.join()
    return 'a second run waits with a line: %s' % ('yes' if 'the trees: waits for a use dumps' in said.getvalue() else 'no')


def keyed(rewrite, home, broken):
    line = command(home, 'src/a.c', '-DONE')
    key = rewrite.key_of(home, line, {})
    held = 'trees.' + ('zz' if broken else key[-2:])
    helper = subprocess.Popen([sys.executable, str(Path(rewrite.__file__).parent / 'locks.py'), str(home / 'locks'), '60',
                               held], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
    helper.stdout.readline()
    said = io.StringIO()

    def run():
        with contextlib.redirect_stdout(said):
            rewrite.dumps(home, [('src/a.c', line)], 1, home / 'build' / 'trees', lambda root, path, tree: tree)
    thread = threading.Thread(target=run)
    thread.start()
    start = time.monotonic()
    while thread.is_alive() and 'waits for' not in said.getvalue() and time.monotonic() - start < 30:
        time.sleep(0.05)
    helper.stdin.close()
    helper.wait()
    thread.join()
    return 'a run waits for the key that another run dumps: %s' % (
        'yes' if 'the trees: waits for the use %s' % held in said.getvalue() else 'no')


KINDS = {'variants': variants, 'pasted': pasted, 'header': header, 'again': again, 'empty': empty, 'waits': waits, 'keyed': keyed, 'reversed': reversed_order}


def main():
    root, case = Path(sys.argv[1]), Path(sys.argv[2])
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    for number, line in enumerate(sys.stdin):
        print('row %d:' % (number + 1), flush=True)
        kind, *rest = line.split()
        home = case / str(number)
        prepared(home)
        sys.modules.pop('rewrite', None)
        import rewrite
        print(KINDS[kind](rewrite, home, bool(rest)), flush=True)
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()
