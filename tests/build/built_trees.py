# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import argparse
import sys
from pathlib import Path

# Runs trees_built of test.py with stand-in builds, and prints which trees --build builds.
PLAIN = {'name': 'plain', 'claims': {'status': 0}, 'false': {'claims': {'status': 1}}}
FLIPPED = {'name': 'flipped', 'claims': {'status': 0}, 'false': {'fail': {'malloc': 1}}}
FAILING = {'name': 'failing', 'fail': {'malloc': 2}, 'claims': {'status': 2}, 'false': {'fail': {'malloc': 1}}}
GROUPS = {'plain': [PLAIN], 'flipped': [PLAIN, FLIPPED], 'failing': [PLAIN, FAILING], 'picked': [PLAIN, FAILING],
          'flags': [PLAIN], 'none': []}


def answer(test, mode):
    made = []

    def changed(args, run, write, prepared=None, uses=None):
        made.append(run)
        return None, {}, None, {}, []
    test.changed = changed
    test.groups_of = lambda config, values, folder: [('group', GROUPS[mode])] if GROUPS[mode] else []
    args = argparse.Namespace(part=None, group=None, k=['plain'] if mode == 'picked' else None, broken=False,
                              branches=mode == 'flags', leaks=mode == 'flags')
    said = test.trees_built(args, {}, {})
    return 'the line ends with: %s\nthe trees: %s' % (said or 'nothing', ', '.join(made) or 'none')


def main():
    root = Path(sys.argv[1])
    sys.path.insert(0, str(root / '.toolchain' / 'tools'))
    import test
    for number, line in enumerate(sys.stdin):
        print('row %d:' % (number + 1), flush=True)
        print(answer(test, line.strip()), flush=True)
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()
