# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
"""The rule of the artifacts that a run builds, over generated artifacts and cases.

Usage: rules_needed.py <root> <seeds>. The file seeds holds 1 seed on each line, and each line of the input is a
variant, as a table: rule, or a cut that replaces 1 text of test.py, which must fail the rule.
The rule: needed_only keeps each artifact that is no program, each program that a use or a kept artifact names, by its
file or by its name, and no other program. With shipped, it also keeps each program that is no test.
Each seed draws a graph of artifacts, of which each may name others, and a list of uses.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rule_tools import Mix, chosen, loaded, reached, rows, seeds_of, summary, told  # noqa: E402

KINDS = {'program': {'output': '{name}{exe}'}, 'library': {'output': '{name}{library}'}, 'cut': {'output': '{name}.h'}}
SUFFIX = {'program': '{exe}', 'library': '{library}', 'cut': '.h'}
REACH = ['a dropped program', 'a program behind a program', 'a program behind a library', 'a kept program that ships',
         'a program named inside a text', 'a program of a variant']
SEEN = set()
CUTS = {
    'alone': ("waiting += [name for text in strings({key", "waiting += [] and [name for text in strings({key"),
    'every': ("if not droppable]", "]"),
    'dropped': ("(artifact.get('test') or not shipped)", "True"),
    'whole': ("if '{out}/' in text else []", "if False else []"),
    'path': ("rsplit('/', 1)[-1].replace('{exe}', '')", "rsplit('/', 1)[-1]"),
}


def drawn(mix):
    """The artifacts, the edges among them by index, the uses, and the indexes that the uses name."""
    count = 4 + mix.below(8)
    kinds = [mix.pick(['program', 'program', 'program', 'library', 'cut']) for _ in range(count)]
    tests = [mix.below(3) > 0 for _ in range(count)]
    edges = [[other for other in range(count) if other != at and mix.below(6) == 0] for at in range(count)]
    files = ['{out}/' + ('sub/' if mix.below(2) else '') + 'a%d_' % at + SUFFIX[kinds[at]] for at in range(count)]
    config, at = {'kinds': KINDS, 'targets': {}, 'artifact': []}, 0
    while at < count:
        row = {'name': 'a%d_' % at, 'kind': kinds[at], 'test': tests[at],
               'inputs': [files[other] for other in edges[at]]}
        config['artifact'].append(row)
        if at + 1 < count and kinds[at + 1] == kinds[at] and mix.below(2):
            at += 1
            row['variants'] = [{'name': 'a%d_' % at, 'test': tests[at], 'inputs': [files[one] for one in edges[at]]}]
            edges[at - 1] = edges[at - 1] + [at] + edges[at]
            SEEN.add('a program of a variant')
        at += 1
    named = [at for at in range(count) if mix.below(5) == 0]
    uses = [{'run': [files[at]]} if mix.below(2) else {'stdin': 'run %s, then end' % files[at]} for at in named]
    if any('stdin' in use for use in uses):
        SEEN.add('a program named inside a text')
    return config, kinds, tests, edges, uses, named


def wanted(kinds, tests, edges, named, shipped):
    kept = {at for at, kind in enumerate(kinds) if kind != 'program' or (shipped and not tests[at])}
    todo = sorted(kept | set(named))
    kept = set()
    while todo:
        at = todo.pop()
        if at in kept:
            continue
        kept.add(at)
        for other in edges[at]:
            if kinds[other] == 'program' and other not in named:
                SEEN.add('a program behind a ' + ('program' if kinds[at] == 'program' else 'library'))
        todo += edges[at]
    if len(kept) < len(kinds):
        SEEN.add('a dropped program')
    if shipped and any(kinds[at] == 'program' and not tests[at] for at in kept):
        SEEN.add('a kept program that ships')
    return kept


def one_seed(test, seed):
    mix = Mix(seed)
    for shipped in (False, True):
        config, kinds, tests, edges, uses, named = drawn(mix)
        want = {'a%d_' % at for at in wanted(kinds, tests, edges, named, shipped)}
        got = test.needed_only(config, {'out': 'out', 'exe': '.exe', 'library': '.dll'}, uses, shipped)
        have = {artifact['name'] for artifact in got['artifact']}
        if have != want:
            return 'too many %s, too few %s' % (sorted(have - want), sorted(want - have))
    return None


def variant(name, root, seeds):
    test, failed = loaded(root / '.toolchain' / 'tools' / 'test.py', 'test', chosen([name], CUTS)), []
    SEEN.clear()
    for seed in seeds:
        fault = one_seed(test, seed)
        if fault:
            failed.append(seed)
            print('seed %d: %s' % (seed, fault))
    missing = reached('needed artifacts', REACH, SEEN)
    if not missing:
        print('the needed artifacts rule reached each kind of input')
    status = summary('needed artifacts', failed, len(seeds)) or (1 if missing else 0)
    told(name, status)
    return status


def main():
    root, seeds = Path(sys.argv[1]), seeds_of(sys.argv[2])
    return rows(lambda name: variant(name, root, seeds))


if __name__ == '__main__':
    sys.exit(main())
