# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""Writes the transcripts of the twin suite: python tests/twin/expect.py <twin-host> <copies>.

Each case of tests/cases/twin.toml with TWIN_EXPECT gets one file. It holds a section for each input
of its rows: a line "== <input>", then each line that the case prints. The host runs the inputs of a
case in one process, in the order of the rows, as the test does. Both backends must print the same
bytes, so a file is written once and checked on each backend.
"""
import os
import re
import subprocess
import sys
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
STATUS = re.compile(r'status -?[0-9]+')


def inputs(case):
    """Gives the inputs of the rows of a case that a transcript names, each once."""
    found = []
    for row in case.get('rows', []):
        if ':' not in row['in'] and row['in'] not in found:
            found.append(row['in'])
    return found


def printed(host, copies, names):
    """Gives the lines that each input prints, in one process. A row ends with a status and a blank line."""
    env = {key: value for key, value in os.environ.items() if key != 'TWIN_EXPECT'}
    env['TEST_COPIES'] = copies
    run = subprocess.run([host], input=''.join(name + '\n' for name in names), env=env, cwd=ROOT,
                         capture_output=True, text=True, timeout=600, check=False)
    lines = run.stdout.splitlines()
    found, block, k = {}, [], 0
    while k < len(lines) and len(found) < len(names):
        if STATUS.fullmatch(lines[k]) and k + 1 < len(lines) and not lines[k + 1]:
            found[names[len(found)]], block = block, []
            k += 2
            continue
        block.append(lines[k])
        k += 1
    if len(found) != len(names):
        sys.exit('expect.py: %d of %d inputs printed a status' % (len(found), len(names)))
    return found


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__.splitlines()[0])
    host, copies = str(Path(sys.argv[1]).resolve()), str(Path(sys.argv[2]).resolve())
    with open(ROOT / 'tests/cases/twin.toml', 'rb') as file:
        cases = tomllib.load(file)['case']
    for case in cases:
        expect = case.get('env', {}).get('TWIN_EXPECT')
        if not expect:
            continue
        names = inputs(case)
        found = printed(host, copies, names)
        text = ''.join('== %s\n%s' % (name, ''.join(line + '\n' for line in found[name])) for name in names)
        (ROOT / expect).parent.mkdir(parents=True, exist_ok=True)
        (ROOT / expect).write_text(text, newline='\n')
        print('wrote %s: %d inputs' % (expect, len(names)))


if __name__ == '__main__':
    main()
