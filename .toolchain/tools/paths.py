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
        if not exception.get('paths') or not exception.get('why'):
            die('[[paths.exception]]: each exception states its paths and why')
        exception['excused'] = 0
    return listed


def excused(path, listed):
    found = [exception for exception in listed if any(fnmatch.fnmatch(path, name) for name in exception['paths'])]
    for exception in found:
        exception['excused'] += 1
    return bool(found)


def machine(path, data):
    if b'\0' in data:
        return []
    text = data.decode('utf-8', 'replace')
    return [(path, text.count('\n', 0, m.start()) + 1, 'a path of a machine: %s' % m.group().strip())
            for m in MACHINE.finditer(text)]


def main():
    root = arguments().root
    listed = exceptions(root)
    paths = [path for path in ours(root, tests=True) if not excused(path, listed)]
    found = sorted(fault for path in paths for fault in machine(path, (root / path).read_bytes()))
    faults = ['%s:%d: %s' % fault for fault in found]
    faults += ['[[paths.exception]] %s excuses no file' % ', '.join(exception['paths'])
               for exception in listed if not exception['excused']]
    report(faults, len(paths))


if __name__ == '__main__':
    main()
