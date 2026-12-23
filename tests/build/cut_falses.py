# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import re
import sys
import tomllib
from pathlib import Path

# The rule of the falses of the cuts: docs/intern/wasm_stack.c.md, *The cuts*.
# A false of a cut runs a cut build, or names a cut word, or names a line of a cut in refused. Each false of a cut
# gives exactly 1 cut word, a define that a header of src guards, and its refused names exactly 1 line of a cut:
# cut: <that word>.
# Usage: cut_falses.py <root>, then 1 row a line on the input: none, or a fake false that the rule must refuse,
# no-word or other-cut.
END = chr(10)
WORD = re.compile(r'^(?:WASM|SCAN)_CUT_[A-Z0-9_]+$')
BUILD = re.compile(r'(?:-cut[{]exe[}]|/bridge_wasm_cut[{]library[}])$')
GUARD = re.compile(r'#if defined[(]((?:WASM|SCAN)_CUT_[A-Z0-9_]+)[)] && !defined[(]TEST_BUILD[)]')
FAKES = {
    'none': [],
    'no-word': [('a fake false of a cut build with no cut word',
                 ['{out}/wasm-scan-rules-cut{exe}', '{seeds}'], ['cut: SCAN_CUT_SHORT'])],
    'other-cut': [('a fake false whose refused names another cut',
                   ['host', 'WASM_CUT_TYPE_I32'], ['cut: WASM_CUT_TYPE_I64'])],
}


def known(root):
    found = set()
    for header in ('wasm_inside.h', 'wasm_scan.h'):
        found.update(GUARD.findall((root / 'src' / header).read_text(encoding='utf-8')))
    return found


def falses(root):
    for path in sorted((root / 'tests' / 'cases').glob('*.toml')):
        for case in tomllib.loads(path.read_text(encoding='utf-8')).get('case', []):
            false = case.get('false', {})
            if 'run' in false:
                yield case['name'], false['run'], false.get('refused', [])
            for row in case.get('rows', []):
                yield row['name'], row['false'].split(), row.get('refused', [])


def of_a_cut(words, lines):
    return bool(lines) or any(WORD.match(word) or BUILD.search(word) or word == 'bridge_wasm_cut' for word in words)


def fault(words, lines, cuts):
    picked = [word for word in words if WORD.match(word)]
    if len(picked) != 1:
        return 'gives %d cut words, and a false of a cut gives 1' % len(picked)
    if picked[0] not in cuts:
        return 'gives %s, which no header of src guards' % picked[0]
    if lines != ['cut: ' + picked[0]]:
        return 'names %s in refused, and its cut needs only cut: %s' % (lines or 'no line of a cut', picked[0])
    return None


def answer(root, plant):
    cuts = known(root)
    seen = 0
    said = []
    for name, words, refused in list(falses(root)) + FAKES[plant]:
        lines = [text for text in refused if text.startswith('cut:')]
        if not of_a_cut(words, lines):
            continue
        seen += 1
        why = fault(words, lines, cuts)
        if why:
            said.append('%s: %s' % (name, why))
    return END.join(said + ['the falses of the cuts: %d falses, %d fail' % (seen, len(said))])


def main():
    root = Path(sys.argv[1])
    for number, line in enumerate(sys.stdin):
        print('row %d:' % (number + 1), flush=True)
        print(answer(root, line.strip() or 'none'), flush=True)
        print('row %d done' % (number + 1), flush=True)


if __name__ == '__main__':
    main()
