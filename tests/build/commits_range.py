# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import os
import subprocess
import sys
from pathlib import Path

OWN = {'good': 'fix(range): add a commit of the branch', 'bad': 'Add a commit of the branch'}
ENV = dict(os.environ, GIT_AUTHOR_NAME='case', GIT_AUTHOR_EMAIL='case@case', GIT_COMMITTER_NAME='case',
           GIT_COMMITTER_EMAIL='case@case', GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM='1')


def git(where, *words):
    done = subprocess.run(['git', '-C', str(where)] + list(words), capture_output=True, text=True, env=ENV)
    if done.returncode:
        sys.exit('git %s: %s' % (' '.join(words), done.stderr.strip()))


def laid(folder, start, own):
    origin, work = folder / 'origin', folder / 'work'
    work.mkdir(parents=True)
    git(folder, 'init', '-q', '--bare', '-b', 'dev', str(origin))
    git(work, 'init', '-q', '-b', 'dev')
    git(work, 'commit', '-q', '--allow-empty', '-m', 'docs(range): start the history')
    git(work, 'branch', 'main')
    git(work, 'commit', '-q', '--allow-empty', '-m', 'feat(range): add a commit of dev')
    git(work, 'checkout', '-q', 'main')
    git(work, 'merge', '-q', '--no-ff', 'dev', '-m', 'Release v0.5.1: promote dev into main (#1)')
    git(work, 'remote', 'add', 'origin', str(origin))
    git(work, 'push', '-q', 'origin', 'dev', 'main')
    git(work, 'checkout', '-q', '-b', 'branch', 'origin/' + start)
    git(work, 'commit', '-q', '--allow-empty', '-m', OWN[own])
    git(work, 'branch', '-q', '-D', 'dev', 'main')
    return work


def main():
    root, case = Path(sys.argv[1]), Path(sys.argv[2])
    for number, line in enumerate(sys.stdin):
        print('row %d:' % (number + 1), flush=True)
        start, own = line.split()
        work = laid(case / str(number), start, own)
        done = subprocess.run([sys.executable, str(root / '.toolchain' / 'tools' / 'commits.py'), '--root', str(work)],
                              capture_output=True, text=True, env=ENV)
        print('from %s, the check gives %d: %s' % (start, done.returncode, ' / '.join(done.stdout.strip().split('\n'))))
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()
