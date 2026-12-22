# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""Copies the folder of a source and drops one check from the copy, for the false variant of the twin rule."""
import re
import shutil
import sys
from pathlib import Path


def main(argv):
    source, out, pattern, count = Path(argv[1]), Path(argv[2]), re.compile(argv[3]), int(argv[4])
    lines = source.read_text().splitlines(keepends=True)
    found = [k for k, line in enumerate(lines) if pattern.search(line)]
    if len(found) != 1:
        print('%s: the check %s is found %d times, and blind.py drops it only when it is found 1 time'
              % (source.as_posix(), argv[3], len(found)))
        return 1
    shutil.rmtree(out, ignore_errors=True)
    shutil.copytree(source.parent, out)
    del lines[found[0]:found[0] + count]
    (out / source.name).write_text(''.join(lines), newline='\n')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
