# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import os
import subprocess
import sys
from pathlib import Path

SLASH = chr(92)
END = chr(10)
DRIVE = 'D' + ':/Work/notes'
HOME = '/' + 'home/case/notes'
ESCAPED = 'D' + ':' + SLASH * 2 + 'Work'
OTHER = 'E' + ':/Other'
COLON = SLASH + 'u003A'
TEXT = {'drive': 'Read %s.' % DRIVE + END, 'home': 'Read %s.' % HOME + END,
        'escaped': 'Read "%s".' % ESCAPED + END,
        'clean': 'Read https://example.org/a/b, print %d:' + SLASH + 'n, and keep ~/notes.' + END,
        'excused': 'Read %s.' % DRIVE + END, 'other': 'Read %s and %s.' % (DRIVE, OTHER) + END,
        'stale': 'Read nothing.' + END}
EXCEPTION = ('[[paths.exception]]' + END + 'paths = ["docs/a.md"]' + END + 'texts = ["%s"]' + END
             + 'why = "A case."' + END)
ENV = dict(os.environ, GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM='1')


def laid(folder, kind):
    (folder / 'docs').mkdir(parents=True)
    (folder / 'docs' / 'a.md').write_text(TEXT[kind], encoding='utf-8', newline=END)
    if kind in ('excused', 'other', 'stale'):
        (folder / '.toolchain' / 'config').mkdir(parents=True)
        named = ('Z' + COLON + '/gone') if kind == 'stale' else DRIVE.replace(':', COLON)
        (folder / '.toolchain' / 'config' / 'checks.toml').write_text(EXCEPTION % named, encoding='utf-8',
                                                                      newline=END)
    done = subprocess.run(['git', 'init', '-q', str(folder)], capture_output=True, text=True, env=ENV)
    if done.returncode:
        sys.exit('git init: %s' % done.stderr.strip())


def main():
    root, case = Path(sys.argv[1]), Path(sys.argv[2])
    for number, line in enumerate(sys.stdin):
        kind = line.strip()
        folder = case / str(number)
        laid(folder, kind)
        done = subprocess.run([sys.executable, str(root / '.toolchain' / 'tools' / 'paths.py'), '--root', str(folder)],
                              capture_output=True, text=True, env=ENV)
        print('%s: the check gives %d: %s' % (kind, done.returncode, ' / '.join(done.stdout.strip().split(END))))
        print('', flush=True)


if __name__ == '__main__':
    main()
