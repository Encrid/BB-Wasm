# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import os
import shutil
import subprocess
import sys
from pathlib import Path

# Writes a message file as git gives it to the hook commit-msg, and prints what commits.py --message says of it.
END = chr(10)
ENV = dict(os.environ, GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM='1')
SCISSORS = '# ------------------------ >8 ------------------------'
TEXTS = {
    'good': ['fix(test): make the change'],
    'bad': ['make the change'],
    'scissors': ['fix(test): make the change', '# Please enter the commit message.', '#', SCISSORS, 'diff --git a/x b/x'],
    'scissors-two': ['fix(test): make the change', 'and a second line', '#', SCISSORS, 'diff --git a/x b/x'],
    'note': ['fix(test): make the change', '# a note'],
    'note-template': ['fix(test): make the change', '# a note', '#'],
}


def answer(root, folder, kind):
    shutil.copytree(root / '.toolchain', folder / '.toolchain', ignore=shutil.ignore_patterns('tests', 'docs',
                                                                                              '__pycache__'))
    subprocess.run(['git', 'init', '-q', str(folder)], capture_output=True, env=ENV)
    message = folder / 'COMMIT_EDITMSG'
    message.write_text(END.join(TEXTS[kind]) + END, encoding='utf-8', newline=END)
    done = subprocess.run([sys.executable, str(folder / '.toolchain' / 'tools' / 'commits.py'), '--root', str(folder),
                           '--message', str(message)], capture_output=True, text=True, env=ENV)
    return 'commits.py gives %d: %s' % (done.returncode, ' / '.join((done.stdout + done.stderr).split(END)).strip(' /'))


def main():
    root, case = Path(sys.argv[1]), Path(sys.argv[2])
    for number, line in enumerate(sys.stdin):
        print('row %d:' % (number + 1), flush=True)
        print(answer(root, case / str(number), line.strip()), flush=True)
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()
