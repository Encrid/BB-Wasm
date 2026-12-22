# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import fnmatch
import re

from shared import arguments, config, die, ours, report

NAME = r'[A-Za-z0-9._~-]'
DRIVE = r'(?:(?<=-[IL])|(?<![A-Za-z0-9_%]))[A-Za-z]:(?:/(?=' + NAME + r')|(?:\\{4}|\\{2}|\\)(?=' + NAME + '{2}))'
ROOTS = r'(?<![A-Za-z0-9_.~#\]:])/(?:home|Users|root|var/folders|mnt/[a-z])/(?=' + NAME + ')'
BASH = r'(?<![A-Za-z0-9_.~#\]:/-])/[a-z]/(?:Users|Windows|Program Files|Work|Projects)/'
SHARE = r'(?<![\\A-Za-z0-9])(?:\\{4}|\\{2})(?:wsl\$|wsl\.localhost|[A-Za-z][A-Za-z0-9-]+(?:\\{2}|\\)(?=' + NAME + '{2}))'
MACHINE = re.compile('|'.join((DRIVE, ROOTS, BASH, SHARE)))


def whole(text):
    found = MACHINE.match(text) if isinstance(text, str) else None
    return bool(found) and len(text) > found.end() and re.match(NAME, text[found.end()]) is not None


def exceptions(root):
    listed = config(root).get('paths', {}).get('exception', [])
    for exception in listed:
        named = [exception.get(key) for key in ('paths', 'texts')]
        if not all(isinstance(one, list) and one and all(isinstance(item, str) for item in one) for one in named) \
                or not exception.get('why'):
            die('[[paths.exception]]: each exception states a list of paths, a list of texts and why')
        for text in exception['texts']:
            if not whole(text):
                die('[[paths.exception]] %s: the text %s is no whole path of a machine: a drive or a root, '
                    'a separator and a name' % (', '.join(exception['paths']), text))
        exception['used'] = set()
    return listed


def matched(path, pattern):
    parts, wanted = path.split('/'), pattern.split('/')
    return len(parts) == len(wanted) and all(fnmatch.fnmatchcase(part, one) for part, one in zip(parts, wanted))


def excused(path, text, at, listed):
    for exception in listed:
        for pattern in (one for one in exception['paths'] if matched(path, one)):
            for allowed in (one for one in exception['texts'] if text.startswith(one, at)):
                exception['used'].add((pattern, allowed))
                return True
    return False


def machine(path, data, listed):
    if b'\0' in data:
        return []
    text = data.decode('utf-8', 'replace')
    return [(path, text.count('\n', 0, m.start()) + 1, 'a path of a machine: %s' % m.group().strip())
            for m in MACHINE.finditer(text) if not excused(path, text, m.start(), listed)]


def main():
    root = arguments().root
    listed = exceptions(root)
    paths = ours(root, tests=True)
    found = sorted(fault for path in paths for fault in machine(path, (root / path).read_bytes(), listed))
    faults = ['%s:%d: %s' % fault for fault in found]
    faults += ['[[paths.exception]] %s: the text %s excuses nothing' % (pattern, allowed)
               for exception in listed for pattern in exception['paths'] for allowed in exception['texts']
               if (pattern, allowed) not in exception['used']]
    report(faults, len(paths))


if __name__ == '__main__':
    main()
