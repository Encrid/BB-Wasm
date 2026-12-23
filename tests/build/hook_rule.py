# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import os
import shutil
import subprocess
import sys
from pathlib import Path

# The rule of the hook: for a drawn message, way of git, commit.cleanup and editor, the hook commit-msg of fetch
# takes the commit if and only if the message that git writes has the form of [commits].
# Each seed runs the same steps in 2 repositories: one with the hook, and one with no hook, whose commit shows the
# message that git writes. Each line of the input names a mode. The mode cut gives the hook a commits.py that does not
# read commit.cleanup. The rule counts its reach: the runs of the hook with a commit.cleanup that is set.
# The hook cannot tell a git commit in a cherry-pick (way pick-m) from --continue, so it takes it, and CI checks it.
# There, the rule asks only that the hook takes each message that has the form.
ENV = {name: value for name, value in os.environ.items() if name != 'GIT_EDITOR'}
ENV.update(GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM='1')
HOOKED = 'import sys; sys.path.insert(0, sys.argv[1]); import fetch; from pathlib import Path; fetch.hooked(Path(sys.argv[2]))'
MASK = (1 << 64) - 1
SUBJECTS = ('fix(test): make the change', 'make the change', 'fix(test): ' + ' '.join(['word'] * 21),
            'fix(test): make the change   ')
EXTRAS = ('# a note', '', 'a body line', '   ', '#')
WAYS = ('plain', 'merge', 'pick', 'pick-m', 'revert', 'conflict')
CLEANUPS = ('strip', 'whitespace', 'verbatim', 'scissors', 'default')
EDITORS = ('git-editor', 'core-editor', 'none')
EDIT = ('import sys\nfrom pathlib import Path\npath = Path(sys.argv[1])\n'
        'kept = [line for line in path.read_text(encoding="utf-8").split(chr(10)) if line.startswith("#")]\n'
        'path.write_text(Path(%r).read_text(encoding="utf-8") + chr(10).join(kept), encoding="utf-8")\n')


def drawn(seed):
    state = (seed * 0x9E3779B97F4A7C15) & MASK or 1
    while True:
        state ^= (state << 13) & MASK
        state ^= state >> 7
        state ^= (state << 17) & MASK
        yield state


def pick(draw, items):
    return items[next(draw) % len(items)]


def git(repo, *more, env=None):
    done = subprocess.run(['git', '-C', str(repo)] + list(more), capture_output=True, text=True, env=env or ENV)
    return done.returncode, done.stdout + done.stderr


def head(repo):
    return git(repo, 'rev-parse', '-q', '--verify', 'HEAD')[1].strip()


def written(repo, name, text):
    (repo / name).write_text(text, encoding='utf-8', newline='\n')
    git(repo, 'add', '-A')


def made(root, folder, cleanup):
    shutil.copytree(root / '.toolchain', folder / '.toolchain', ignore=shutil.ignore_patterns('tests', 'docs',
                                                                                               '__pycache__'))
    git(folder.parent, 'init', '-q', '-b', 'main', str(folder))
    with (folder / '.git' / 'config').open('a', encoding='utf-8', newline='\n') as config:
        config.write('[user]\n\tname = hook\n\temail = hook@example.invalid\n[core]\n\tautocrlf = false\n'
                     '[commit]\n\tstatus = false\n\tcleanup = %s\n' % cleanup)
    written(folder, 'x.txt', 'zero\n')
    git(folder, 'commit', '-q', '--no-verify', '-m', 'feat(test): add the toolchain')
    return folder


def hooked(folder, cut):
    if cut:
        tool = folder / '.toolchain' / 'tools' / 'commits.py'
        text = tool.read_text(encoding='utf-8')
        if "git_setting(root, 'commit.cleanup', 'default')" not in text:
            sys.exit('hook_rule.py: commits.py reads commit.cleanup in another way, so the cut does not apply')
        tool.write_text(text.replace("git_setting(root, 'commit.cleanup', 'default')", "'default'"), encoding='utf-8')
    subprocess.run([sys.executable, '-c', HOOKED, str(folder / '.toolchain' / 'tools'), str(folder)],
                   capture_output=True, text=True, env=ENV)
    hooks = Path(git(folder, 'rev-parse', '--path-format=absolute', '--git-path', 'hooks')[1].strip())
    (hooks / 'commit-msg').replace(hooks / 'commit-msg.real')
    (hooks / 'commit-msg').write_text('#!/bin/sh\n: > "%s"\nexec "%s" "$@"\n' % (
        (folder.parent / ('%s.ran' % folder.name)).as_posix(), (hooks / 'commit-msg.real').as_posix()),
        encoding='utf-8', newline='\n')
    (hooks / 'commit-msg').chmod(0o755)
    return folder


def prepared(repo, way, text):
    git(repo, 'branch', 'side')
    if way == 'plain':
        written(repo, 'y.txt', 'one\n')
        return
    written(repo, 'x.txt', 'one\n')
    git(repo, 'commit', '-q', '--no-verify', '-m', 'fix(test): make the change 1')
    git(repo, 'checkout', '-q', 'side')
    written(repo, 'x.txt' if way != 'pick' else 'z.txt', 'two\n')
    git(repo, 'commit', '-q', '--no-verify', '--cleanup=verbatim', '-F', str(repo.parent / 'text'))
    git(repo, 'checkout', '-q', 'main')
    if way in ('merge', 'conflict', 'pick-m'):
        git(repo, 'merge', 'side') if way == 'merge' else git(repo, 'cherry-pick', 'side')
        written(repo, 'x.txt', 'three\n')
        place = Path(git(repo, 'rev-parse', '--absolute-git-dir')[1].strip()) / 'MERGE_MSG'
        if place.is_file():
            rest = [line for line in place.read_text(encoding='utf-8').split('\n') if line.startswith('#')]
            place.write_text(text + '\n'.join(rest), encoding='utf-8', newline='\n')


def committed(repo, way, editing, case):
    script = case / 'editor.py'
    env, edit = ENV, []
    if editing == 'git-editor':
        env = dict(ENV, GIT_EDITOR='"%s" "%s"' % (Path(sys.executable).as_posix(), script.as_posix()))
    if editing == 'core-editor':
        git(repo, 'config', 'core.editor', '"%s" "%s"' % (Path(sys.executable).as_posix(), script.as_posix()))
    if editing != 'none':
        edit = ['-e']
    message = str(case / 'text')
    commands = {'plain': ['commit', '-q'] + (['-F', message] if editing == 'none' else []),
                'merge': ['commit', '-q'] + (['--no-edit'] if editing == 'none' else []),
                'pick': ['cherry-pick'] + (['-e'] if edit else []) + ['side'],
                'pick-m': ['commit', '-q', '-F', message],
                'revert': ['revert'] + (['-e'] if edit else ['--no-edit']) + ['HEAD'],
                'conflict': ['cherry-pick', '--continue'] + ([] if edit else ['--no-edit'])}
    return git(repo, *commands[way], env=env)


def seeded(root, case, seed, cut, rules, faults):
    draw = drawn(seed)
    text = '\n'.join([pick(draw, SUBJECTS)] + [pick(draw, EXTRAS) for _ in range(next(draw) % 3)]) + '\n'
    way, cleanup, editing = pick(draw, WAYS), pick(draw, CLEANUPS), pick(draw, EDITORS)
    case = case / str(seed)
    if case.exists():
        shutil.rmtree(case, onexc=lambda function, path, _: (os.chmod(path, 0o700), function(path)))
    case.mkdir(parents=True)
    (case / 'text').write_text(text, encoding='utf-8', newline='\n')
    (case / 'editor.py').write_text(EDIT % str(case / 'text'), encoding='utf-8')
    said = {}
    prepared(made(root, case / 'bare', cleanup), way, text)
    shutil.copytree(case / 'bare', case / 'hooked')
    hooked(case / 'hooked', cut)
    for name in ('hooked', 'bare'):
        repo = case / name
        before = head(repo)
        status, output = committed(repo, way, editing, case)
        changed = head(repo) != before
        message = git(repo, 'log', '-1', '--format=%B')[1].rstrip('\n') if changed else None
        said[name] = (changed, message, output)
    if not (case / 'hooked.ran').is_file():
        return 'not run', None, cleanup
    took, _, output = said['hooked']
    wrote, message, _ = said['bare']
    form = wrote and not faults(message, rules)
    what = '%s, cleanup %s, editor %s, message %r' % (way, cleanup, editing, text)
    if way == 'pick-m' and took and not form:
        return 'blind', None, cleanup
    if took != bool(form):
        return 'fail', '%s: the hook %s, and git writes %r, which the form %s' % (
            what, 'took it' if took else 'refused it', message, 'takes' if form else 'refuses'), cleanup
    return 'pass', None, cleanup


def main():
    root, seeds, work = Path(sys.argv[1]), [int(one) for one in sys.argv[2].split(',')], Path(sys.argv[3])
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import commits
    import shared
    rules = shared.config(root)['commits']
    for number, line in enumerate(sys.stdin):
        mode = line.strip()
        print('row %d:' % (number + 1), flush=True)
        counts = {'pass': 0, 'fail': 0, 'not run': 0, 'blind': 0, 'set': 0}
        for seed in seeds:
            verdict, said, cleanup = seeded(root, work / 'hook' / mode, seed, mode == 'cut', rules, commits.faults)
            counts[verdict] += 1
            counts['set'] += verdict != 'not run' and cleanup != 'default'
            if said:
                print('seed %d: %s' % (seed, said))
        print('the hook rule, %s: %d seeds, %d fail, %d where git runs no hook, %d that only CI checks, '
              'reach: %d hooked runs with a cleanup set' % (mode, len(seeds), counts['fail'], counts['not run'],
                                                            counts['blind'], counts['set']))
        print('row %d done' % (number + 1))
        print('', flush=True)


if __name__ == '__main__':
    main()
