# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import fnmatch
import re

from shared import arguments, config, die, ours, report

NAME = r'[A-Za-z0-9._~-]'
DRIVE = r'(?:(?<=-[IL])|(?<![A-Za-z0-9_%]))[A-Za-z]:(?:/(?=' + NAME + r')|(?:\\{4}|\\{2}|\\)(?=' + NAME + '{2}))'
ROOTS = r'(?<![A-Za-z0-9_.~#\]:])/(?:home|Users|root|var/folders|mnt/[a-z])/(?=' + NAME + ')'
BASH = r'(?<![A-Za-z0-9_.~#\]:/-])/[a-z]/(?:Users|Windows|Program Files|Work|Projects)/'
SHARE = r'(?<![\\A-Za-z0-9])(?:\\{4}|\\{2})(?:wsl\$|wsl\.localhost|[A-Za-z][A-Za-z0-9-]+(?:\\{2}|\\)(?=' + NAME + '{2}))'
MACHINE = re.compile('|'.join((DRIVE, ROOTS, BASH, SHARE)))
KEY = re.compile(r'[A-Za-z0-9_-]+(?:\.[A-Za-z0-9_-]+)+')
HEADER = re.compile(r'\[\[?([^\[\]]+)\]\]?\s*(?:#.*)?')
ASSIGNED = re.compile(r'([A-Za-z0-9_.-]+)\s*=')
QUOTED = re.compile(r'"(?:[^"\\]|\\.)*"' + r"|'[^']*'")


def whole(text):
    found = MACHINE.match(text) if isinstance(text, str) else None
    return bool(found) and len(text) > found.end() and re.match(NAME, text[found.end()]) is not None


def listed_texts(value):
    return isinstance(value, list) and value and all(isinstance(item, str) for item in value)


def exceptions(root):
    listed = config(root).get('paths', {}).get('exception', [])
    for exception in listed:
        kinds = [key for key in ('texts', 'keys') if key in exception]
        if not listed_texts(exception.get('paths')) or len(kinds) != 1 or not listed_texts(exception[kinds[0]]) \
                or not exception.get('why'):
            die('[[paths.exception]]: each exception states a list of paths, a list of texts or of keys, and why')
        for text in exception.get('texts', []):
            if not whole(text):
                die('[[paths.exception]] %s: the text %s is no whole path of a machine: a drive or a root, '
                    'a separator and a name' % (', '.join(exception['paths']), text))
        for key in exception.get('keys', []):
            if not KEY.fullmatch(key):
                die('[[paths.exception]] %s: the key %s is no key of a table: <table>.<key>'
                    % (', '.join(exception['paths']), key))
        exception['used'] = set()
    return listed


def key_lines(text, key):
    found, current, depth, inside = set(), '', 0, False
    for number, line in enumerate(text.split('\n'), 1):
        bare = line.strip()
        header = HEADER.fullmatch(bare) if depth == 0 else None
        if header:
            current, inside = header.group(1).strip(), False
            continue
        named = ASSIGNED.match(bare) if depth == 0 else None
        if named:
            inside = '.'.join(one for one in (current, named.group(1)) if one) == key
        if inside:
            found.add(number)
        code = QUOTED.sub('', bare).split('#', 1)[0]
        depth += sum(code.count(one) for one in '[{') - sum(code.count(one) for one in ']}')
    return found


def matched(path, pattern):
    parts, wanted = path.split('/'), pattern.split('/')
    return len(parts) == len(wanted) and all(fnmatch.fnmatchcase(part, one) for part, one in zip(parts, wanted))


def excused(path, text, at, listed):
    line = text.count('\n', 0, at) + 1
    for exception in listed:
        for pattern in (one for one in exception['paths'] if matched(path, one)):
            allowed = [one for one in exception.get('texts', []) if text.startswith(one, at)]
            allowed += [one for one in exception.get('keys', []) if path.endswith('.toml') and line in key_lines(text, one)]
            if allowed:
                exception['used'].add((pattern, allowed[0]))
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
    faults += ['[[paths.exception]] %s: the %s %s excuses nothing' % (pattern, kind[:-1], allowed)
               for exception in listed for kind in ('texts', 'keys') for pattern in exception['paths']
               for allowed in exception.get(kind, []) if (pattern, allowed) not in exception['used']]
    report(faults, len(paths))


if __name__ == '__main__':
    main()
