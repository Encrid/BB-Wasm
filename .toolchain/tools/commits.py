# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import codecs
import os
import re
import subprocess
from pathlib import Path

from shared import arguments, config, die, report, repository

BRANCHES = ('dev', 'main')
SCISSORS = ' ------------------------ >8 ------------------------'
AUTO = '#;@!$%^&|:'
STEPS = ('CHERRY_PICK_HEAD', 'REVERT_HEAD')
LINE = re.compile(r'(\w+)(?:\([^()\s]+\))?: (\S.*)')


def faults(message, rules):
    line = LINE.fullmatch(message.split('\n')[0])
    found = ['the message has more than 1 line'] if '\n' in message else []
    if not line:
        found.append('the line is not type(scope): description')
    elif line.group(1) not in rules['types']:
        found.append('the type %s is not in the list' % line.group(1))
    if line and len(line.group(2).split()) > rules['words']:
        found.append('the description has %d words, and %d is the most' % (len(line.group(2).split()), rules['words']))
    return found


def git_setting(root, name, default):
    done = subprocess.run(['git', '-C', str(root), 'config', '--get', name], capture_output=True, text=True)
    return done.stdout.strip() if done.returncode == 0 and done.stdout.strip() else default


def cleaned_by_git(root, lines, char, hooked):
    if hooked and stepped(root):
        return True
    cleanup = git_setting(root, 'commit.cleanup', 'default')
    if cleanup != 'default':
        return cleanup == 'strip'
    if not hooked:
        return char in [line.rstrip() for line in lines]
    return os.environ.get('GIT_EDITOR') != ':'


def stepped(root):
    done = subprocess.run(['git', '-C', str(root), 'rev-parse', '--absolute-git-dir'], capture_output=True, text=True)
    folder = Path(done.stdout.strip()) if done.returncode == 0 else None
    return bool(folder) and any((folder / name).is_file() for name in STEPS)


def message_of(path, root, hooked=False):
    encoding = git_setting(root, 'i18n.commitEncoding', 'utf-8')
    try:
        codecs.lookup(encoding)
    except LookupError:
        encoding = 'utf-8'
    lines = Path(path).read_bytes().decode(encoding, errors='replace').replace('\r', '').split('\n')
    char = git_setting(root, 'core.commentChar', '#')
    if char == 'auto':
        char = next((one for one in AUTO if one + SCISSORS in lines or one in lines), '#')
    lines = lines[:lines.index(char + SCISSORS)] if char + SCISSORS in lines else lines
    worded = any(line.startswith(char) and re.search(r'\w', line[len(char):]) for line in lines)
    noted = worded and not cleaned_by_git(root, lines, char, hooked)
    kept = '\n'.join(line.rstrip() for line in lines if not line.startswith(char)).strip('\n')
    return kept, ['a line that starts with %s may be kept by git: remove it' % char] if noted else []


def published(root):
    found = []
    for branch in BRANCHES:
        for name in ('origin/' + branch, branch):
            done = subprocess.run(['git', '-C', str(root), 'rev-parse', '--verify', '-q', name + '^{commit}'],
                                  capture_output=True)
            if not done.returncode:
                found.append(name)
                break
    return found


def main():
    args = arguments('--commits', '--message', '--hook')
    if args.hook is not None and (args.commits, args.message) != (None, None):
        die('--hook <file> is the run of the hook commit-msg, and takes no --commits or --message')
    if args.message is not None or args.hook is not None:
        flag, path = ('--hook', args.hook) if args.hook is not None else ('--message', args.message)
        if not path or not Path(path).is_file():
            die("%s names no file of a commit message: '%s'" % (flag, path))
        message, noted = message_of(path, args.root, args.hook is not None)
        return report(noted + faults(message, config(args.root)['commits']), 1, 'commit message')
    head = subprocess.run(['git', '-C', str(args.root), 'rev-parse', '--verify', '-q', 'HEAD'], capture_output=True)
    if args.commits is None and not (repository(args.root) and head.returncode == 0):
        return report([], 0, 'commits')
    known = published(args.root) if args.commits is None else []
    span = [args.commits] if args.commits is not None else ['-1', 'HEAD']
    if known:
        span = ['HEAD', '--not'] + known
    done = subprocess.run(['git', '-C', str(args.root), 'log', '-z', '--format=%h%n%B'] + span,
                          capture_output=True, text=True, encoding='utf-8')
    if done.returncode:
        die('git log %s: %s' % (' '.join(span), done.stderr.strip()))
    commits = [entry.strip('\n').partition('\n') for entry in done.stdout.split('\0') if entry.strip()]
    rules = config(args.root)['commits']
    report(['%s: %s' % (name, fault) for name, _, message in commits for fault in faults(message.strip(), rules)],
           len(commits), 'commits')


if __name__ == '__main__':
    main()
