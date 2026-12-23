# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""Shared parts of the rule programs of the tools: the generator, the cut load of a tool, the summary."""
import importlib.util
import sys
import types
from pathlib import Path

MASK = (1 << 64) - 1


class Mix:
    """The splitmix64 generator. One seed gives one stream, on each machine."""

    def __init__(self, seed):
        self.state = seed & MASK

    def next(self):
        self.state = (self.state + 0x9E3779B97F4A7C15) & MASK
        z = self.state
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK
        return z ^ (z >> 31)

    def below(self, count):
        return self.next() % count

    def pick(self, items):
        return items[self.below(len(items))]


def loaded(path, name, cut=None):
    """Loads the tool at path as a module. A cut (text, replacement) replaces a text found 1 time, as tests/cut.py does."""
    source = path.read_text(encoding='utf-8')
    if cut:
        if source.count(cut[0]) != 1:
            sys.exit('%s: the text %r is found %d times, and a cut replaces it only when it is found 1 time'
                     % (path.as_posix(), cut[0], source.count(cut[0])))
        source = source.replace(cut[0], cut[1])
    sys.path.insert(0, str(path.parent))
    module = types.ModuleType(name)
    module.__file__ = str(path)
    exec(compile(source, str(path), 'exec'), module.__dict__)
    sys.modules[name] = module
    return module


def seeds_of(path):
    """The seeds of a rule case: the file {seeds} of the case holds 1 whole number on each line."""
    return [int(one) for one in Path(path).read_text(encoding='utf-8').split()]


def summary(rule, failed, count):
    print('the %s rule: %d seeds hold of %d' % (rule, count - len(failed), count))
    return 1 if failed else 0


def chosen(argv, cuts):
    """The cut that argv names after the root, or None. An unknown name stops the program."""
    name = argv[0] if argv else 'rule'
    if name != 'rule' and name not in cuts:
        sys.exit('unknown variant %s: the variants are rule, %s' % (name, ', '.join(cuts)))
    return None if name == 'rule' else cuts[name]


def rows(run_variant):
    """Runs 1 variant for each line of the input, as a table: rule, or the name of a cut.

    As .toolchain/runtime/rows.h does, each answer starts with the line row <n>:, and ends with the line status <s>,
    the line row <n> done and an empty line.
    """
    for number, line in enumerate(sys.stdin, 1):
        print('row %d:' % number, flush=True)
        status = run_variant(line.strip() or 'rule')
        print('status %d' % status)
        print('row %d done' % number)
        print('', flush=True)
    return 0


def told(name, status):
    """The claim line of a cut: a cut must fail a rule."""
    if name != 'rule':
        print('the cut %s %s the rules' % (name, 'fails' if status else 'holds'))


def reached(rule, wanted, seen):
    """Prints each kind of input that no seed reached, and gives the count of them."""
    missing = [one for one in wanted if one not in seen]
    for one in missing:
        print('the %s rule reached no input of %s' % (rule, one))
    return len(missing)
