# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import fnmatch
import re

from shared import arguments, config, die, ours, report

MACHINE = re.compile(r'(?<![A-Za-z0-9_%])[A-Za-z]:(?:/|\\{1,2})(?=[A-Za-z0-9._~-])|(?<![A-Za-z0-9_.~])/(?:home|Users)/')


def exceptions(root):
    listed = config(root).get('paths', {}).get('exception', [])
    for exception in listed:
        if not exception.get('paths') or not exception.get('texts') or not exception.get('why'):
            die('[[paths.exception]]: each exception states its paths, its texts and why')
        exception['used'] = set()
    return listed


def excused(path, text, at, listed):
    for exception in listed:
        if not any(fnmatch.fnmatch(path, name) for name in exception['paths']):
            continue
        for allowed in exception['texts']:
            if text.startswith(allowed, at):
                exception['used'].add(allowed)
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
    faults += ['[[paths.exception]] %s: the text %s excuses nothing' % (', '.join(exception['paths']), allowed)
               for exception in listed for allowed in exception['texts'] if allowed not in exception['used']]
    report(faults, len(paths))


if __name__ == '__main__':
    main()
