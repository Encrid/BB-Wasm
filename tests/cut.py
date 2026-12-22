# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""Writes a copy of a source with one text replaced, for the build of a false variant.

The text must be in the source 1 time, so a change of the source cannot make the cut miss.
Usage: cut.py <source> <output> <text> [<replacement>]. With no replacement, the text is removed.
"""
import sys
from pathlib import Path


def main(argv):
    source, output, text = Path(argv[1]), Path(argv[2]), argv[3]
    replacement = argv[4] if len(argv) > 4 else ''
    lines = source.read_text()
    if lines.count(text) != 1:
        print('%s: the text %r is found %d times, and cut.py replaces it only when it is found 1 time'
              % (source.as_posix(), text, lines.count(text)))
        return 1
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(lines.replace(text, replacement), newline='\n')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
