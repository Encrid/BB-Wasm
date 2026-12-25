# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import os
import subprocess
import sys
from pathlib import Path

END = chr(10)
COLON = chr(92) + 'u003A'
ENV = dict(os.environ, GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM='1')


def laid(folder, line):
    name, text, body = (part.strip() for part in line.split(' | ', 2))
    (folder / name).parent.mkdir(parents=True)
    (folder / name).write_text(text.replace(' ~~ ', END) + END, encoding='utf-8', newline=END)
    if body:
        (folder / '.toolchain' / 'config').mkdir(parents=True)
        exception = '[[paths.exception]]' + END + END.join(one.strip() for one in body.split(';')) + END
        (folder / '.toolchain' / 'config' / 'checks.toml').write_text(exception.replace(':', COLON),
                                                                      encoding='utf-8', newline=END)
    done = subprocess.run(['git', 'init', '-q', str(folder)], capture_output=True, text=True, env=ENV)
    if done.returncode:
        sys.exit('git init: %s' % done.stderr.strip())


def main():
    root, case = Path(sys.argv[1]), Path(sys.argv[2])
    for number, line in enumerate(sys.stdin):
        print('row %d:' % (number + 1), flush=True)
        folder = case / str(number)
        laid(folder, line.rstrip(END))
        done = subprocess.run([sys.executable, str(root / '.toolchain' / 'tools' / 'paths.py'), '--root', str(folder)],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=ENV)
        print('the check gives %d' % done.returncode)
        print(done.stdout.strip())
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()
