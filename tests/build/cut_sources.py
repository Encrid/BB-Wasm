# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""The cut-source rule: each source-cut variant compiles the sources of its artifact, less exactly the files that
its cuts include, plus its cuts.

python tests/build/cut_sources.py <root>            checks each variant of .toolchain/config/artifacts.toml.
python tests/build/cut_sources.py <root> <file>     checks with the file taken out of each variant that has it:
                                                    the false variant, as a glob that drops a file would do.

A source-cut variant is a variant with its own sources. Its cuts are its files in tests/cuts. Each cut includes
the file of src that it replaces, as "../../src/<file>". The rule expands the globs as the toolchain does, with
files() of .toolchain/tools/shared.py, and claims that the files of the variant are the files of the artifact,
less the included files, plus the cuts. So a glob that drops a file, or keeps the file that a cut replaces, fails.
"""
import re
import sys
import tomllib
from pathlib import Path

INCLUDE = re.compile(r'^#include "\.\./\.\./(src/[^"]+)"$', re.M)


def files(root, patterns):
    """The files of the patterns, as files() of .toolchain/tools/shared.py finds them."""
    found = [p.relative_to(root).as_posix() for pattern in patterns
             for p in sorted(root.glob(pattern)) if p.is_file()]
    return list(dict.fromkeys(found))


def checked(root, artifact, variant, drop):
    """Returns the faults of one variant: the files it lacks, and the files it has too many."""
    base = set(files(root, artifact['sources']))
    have = set(files(root, variant['sources'])) - {drop}
    cuts = {f for f in have if f.startswith('tests/cuts/')}
    replaced = {m for f in cuts for m in INCLUDE.findall((root / f).read_text())}
    want = (base - replaced) | cuts
    faults = ['lacks %s' % f for f in sorted(want - have)] + ['has %s' % f for f in sorted(have - want)]
    if not cuts or not replaced or replaced - base:
        faults.append('its cuts replace %s, and the artifact has %s' % (sorted(replaced), sorted(replaced & base)))
    return faults


def main(argv):
    root, drop = Path(argv[1]), argv[2] if len(argv) > 2 else None
    config = tomllib.loads((root / '.toolchain/config/artifacts.toml').read_text())
    count = bad = 0
    for artifact in config['artifact']:
        for variant in [v for v in artifact.get('variants', []) if 'sources' in v]:
            faults = checked(root, artifact, variant, drop)
            count, bad = count + 1, bad + (1 if faults else 0)
            print('%s %s of %s%s' % ('FAILED' if faults else 'held', variant['name'], artifact['name'],
                ': ' + '; '.join(faults) if faults else ''))
    print('the cut-source rule %s for %d variants' % ('failed' if bad else 'held', count))
    return 1 if bad or not count else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
