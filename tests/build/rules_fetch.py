# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import contextlib
import hashlib
import io
import os
import shutil
import sys
import types
import urllib.error
from pathlib import Path

MASK = (1 << 64) - 1
WRONG = '1' * 64
CUTS = {
    'no-rename': ('            part.replace(path)\n', '            pass\n'),
    'no-recheck': ('if path.is_file() and digest_of(path) != digest:', 'if False:'),
    'no-reuse': ('while not path.is_file():', 'while True:'),
    'no-maker': ('if found != digest:', 'if False:'),
    'append': ("'ab' if got.getcode() == 206 else 'wb'", "'ab'"),
    'no-stop': ('if now == had:', 'if now < had:'),
    'keep-part': ('part.unlink()\n                if kept:', 'if kept:'),
    'no-mirrors': ('if mirrors and not path.is_file():', 'if False:'),
    'mirror-only': ('            any(mirrored(address,',
                    '            return any(mirrored(address,'),
    'no-shuffle': ('random.sample(lines, len(lines))', 'lines'),
    'no-source': ("'%s/%s?source=%s' % (line, file, zig['source'])", "'%s/%s' % (line, file)"),
    'mirror-trusted': ('    if digest_of(part) == digest:', '    if True:'),
    'mirror-keep-bad': ('    part.unlink()\n    print(', '    print('),
    'mirror-raises': ('except (urllib.error.HTTPError, ValueError):', 'except ValueError:'),
    'mirror-restart': ('if not mirror_gives(url, part, had, fetch):', 'if not mirror_gives(url, part, 0, fetch):'),
    'mirror-odd': ('except (urllib.error.HTTPError, ValueError):', 'except urllib.error.HTTPError:'),
    'mirror-once': ('return had > 0 and mirrored(', 'return False and mirrored('),
    'maker-once': ('        kept = size_of(part) > 0\n', '        kept = False\n'),
    'maker-ever': ('                    kept = False\n', ''),
    'refuse-whole': ('if error.code != 416 or not had:', 'if error.code != 416:'),
    'no-rate': ('(spent > grace and size < rate * spent)', 'False'),
    'no-grace': ('(spent > grace and size < rate * spent)', '(size < rate * spent)'),
    'no-size': ('(most and size > most)', 'False'),
    'end-late': ("if getattr(got, 'length', None) == 0:", 'if False:'),
    'list-crash': ('        except OSError as error:', '        except KeyError as error:'),
    'list-odd': (' and line.isascii()', ''),
    'no-length': ("return not getattr(got, 'length', 0)", 'return True'),
    'no-age': (" or time.time() - kept.stat().st_mtime > fetch['mirrors_age']:", ':'),
    'always-list': ("if not kept.is_file() or time.time() - kept.stat().st_mtime > fetch['mirrors_age']:", 'if True:'),
    'empty-list': (" and mirror_lines(part):", ':'),
}


class Loops(Exception):
    pass


def drawn(seed):
    state = seed or 1
    while True:
        state ^= (state << 13) & MASK
        state ^= state >> 7
        state ^= (state << 17) & MASK
        yield state


def pick(draw, items):
    return items[next(draw) % len(items)]


def called(function, *args):
    out, err = io.StringIO(), io.StringIO()
    result, stop = None, None
    try:
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            result = function(*args)
    except SystemExit as error:
        stop = str(error.code)
    except Loops as error:
        stop = 'the download goes on after %s tries' % error
    except Exception as error:
        stop = 'a stop by %s: %s' % (type(error).__name__, error)
    return result, stop, out.getvalue(), err.getvalue()


def said(why):
    return '%s: %s' % (Path(sys.argv[0]).name, why)


def tree_of(folder):
    if not folder.is_dir():
        return {}
    return {path.relative_to(folder).as_posix(): path.read_bytes() for path in sorted(folder.rglob('*'))
            if path.is_file()}


def writable(function, path, _):
    os.chmod(path, 0o700)
    function(path)


def fresh(folder):
    if folder.exists():
        shutil.rmtree(folder, onexc=writable)
    folder.mkdir(parents=True)
    return folder


def archive_state(draw, folder, name, data):
    state = pick(draw, ('none', 'archive', 'changed', 'part', 'part', 'junk'))
    part = b''
    if state == 'archive':
        (folder / name).write_bytes(data)
    if state == 'changed':
        (folder / name).write_bytes(b'not the archive')
    if state in ('part', 'junk'):
        part = data[:1 + next(draw) % (len(data) - 1)] if state == 'part' else b'xyz'
        (folder / (name + '.part')).write_bytes(part)
    return state, part


def archive_want(state, part, name, data, digest, present):
    real, lines = hashlib.sha256(data).hexdigest(), []
    if state in ('archive', 'changed') and not (state == 'archive' and real == digest):
        lines.append('%s in the archives has a different sha256: downloading it again' % name)
    elif state == 'archive':
        return None, lines, {name: data}
    lines.append('downloading %s from byte %d' % (name, len(part)))
    if not present:
        return said('%s stops at %d bytes: run fetch again' % (name, len(part))), lines, \
            {name + '.part': part} if part else {}
    if real != digest:
        lines += ['downloading %s from byte 0' % name] if part else []
        return said('%s is not what the maker publishes: its sha256 is %s' % (name, real)), lines, {}
    return None, lines, {name: data}


def archives(space, draw, where, number):
    fresh(where)
    kinds, name = set(), 'pkg%d.%s' % (next(draw) % 9, pick(draw, ('zip', 'tar.gz', 'tar.xz')))
    data = bytes(next(draw) % 256 for _ in range(20 + next(draw) % 200))
    real = hashlib.sha256(data).hexdigest()
    digest = WRONG if next(draw) % 6 == 0 else real
    folder = fresh(where / digest)
    state, part = archive_state(draw, folder, name, data)
    present = next(draw) % 3 != 0
    source = fresh(where / 'site') / name
    if present:
        source.write_bytes(data)
    want, lines, files = archive_want(state, part, name, data, digest, present)
    kinds.add('kept' if state == 'archive' and digest == real else 'changed' if state in ('archive', 'changed')
              else 'fresh' if state == 'none' else 'part')
    kinds |= {'rewrite'} if state in ('part', 'junk') and present and digest == real else set()
    kinds |= {'stops'} if want and 'stops at' in want else set()
    kinds |= {'maker'} if want and 'maker' in want else set()
    tries = []
    real_download = space['downloaded']

    def counted(*args):
        tries.append(1)
        if len(tries) > 3:
            raise Loops(len(tries))
        return real_download(*args)
    space['downloaded'] = counted
    got, stop, _, err = called(space['shared_archive'], source.as_uri(), digest, folder, {'timeout': 5})
    space['downloaded'] = real_download
    faults = [] if stop == want else ['the stop is %r, not %r' % (stop, want)]
    faults += [] if want or (got and got.name == name) else ['it gives %r, not %s' % (got, name)]
    faults += [] if err.splitlines() == lines else ['it writes %r, not %r' % (err.splitlines(), lines)]
    found = {key: value for key, value in tree_of(folder).items() if key != 'lock'}
    faults += [] if found == files else ['the folder holds %s, not %s' % (sorted(found), sorted(files))]
    return faults, kinds


NOW = 2000000000
LIMITS = {'timeout': 60, 'mirror_timeout': 10, 'mirror_rate': 100, 'mirror_size': 2000, 'mirrors_age': 86400}
ZIG = {'mirrors': 'https://maker/list.txt', 'source': 'zig-fetch'}
SENT = {'good': (64, 0), 'range': (64, 0), 'open': (64, 0), 'bad': (64, 0), 'short': (100, 0), 'short-bad': (100, 0),
        'drop': (64, 0), 'drop-bad': (64, 0), 'slow': (50, 6), 'late': (700, 9), 'crawl': (700, 20), 'endless': (64, 0)}
DROPS = {'drop': lambda data: data, 'drop-bad': lambda data: b'!' * len(data)}
RANGES = ('range', *DROPS)
WAYS = tuple(SENT) + ('error', 'gone', 'refuse', 'odd')
RAISED = {'error': lambda url: urllib.error.HTTPError(url, 403, 'Forbidden', {}, None),
          'refuse': lambda url: urllib.error.HTTPError(url, 416, 'Range', {}, None),
          'gone': lambda url: urllib.error.URLError('timed out'), 'odd': lambda url: ValueError('Invalid IPv6 URL')}


class Answer:
    def __init__(self, clock, code, data, sent, length):
        self.clock, self.code, self.data, self.sent, self.length = clock, code, data, sent, length

    def __enter__(self):
        return self

    def __exit__(self, *_):
        return False

    def getcode(self):
        return self.code

    def read1(self, _):
        step, wait = self.sent
        block, self.data = self.data[:step], self.data[step:]
        self.clock[0] += wait if block else 0
        self.length = self.length if self.length is None else self.length - len(block)
        return block


class Net:
    def __init__(self, sites, data):
        self.sites, self.data, self.clock, self.asked = sites, data, [0], []

    def urlopen(self, asked, timeout):
        start, url = int(asked.headers.get('Range', 'bytes=0-')[6:-1]), asked.full_url
        self.asked.append((url, start, timeout))
        if len(self.asked) > 60:
            raise Loops(len(self.asked))
        way, data = self.sites.get(url, 'gone'), self.data
        if isinstance(way, bytes):
            return Answer(self.clock, 200, way, (64, 0), len(way))
        if way in RANGES and start >= len(data):
            way = 'refuse'
        if way in RAISED:
            raise RAISED[way](url)
        if way == 'range' and start:
            return Answer(self.clock, 206, data[start:], SENT[way], len(data) - start)
        if way in DROPS:
            whole = DROPS[way](data)[start:]
            return Answer(self.clock, 206 if start else 200, whole[:250], SENT[way], len(whole))
        body = {'bad': b'!' * len(data), 'short': data[:100], 'short-bad': b'!' * 100, 'endless': b'?' * 9999}
        return Answer(self.clock, 200, body.get(way, data), SENT[way],
                      None if way in ('open', 'endless') else len(data))


def site_model(way, part, data):
    if way == 'refuse' or (way in RANGES and len(part) >= len(data)):
        return bool(part), part
    if way in RAISED:
        return False, part
    if way in DROPS:
        got = part + DROPS[way](data)[len(part):][:250]
        return len(got) == len(data), got
    ends = {'short': data[:100], 'slow': data[:100], 'short-bad': b'!' * 100, 'endless': b'?' * 2048}
    if way in ends:
        return False, ends[way]
    return True, b'!' * len(data) if way == 'bad' else part + data[len(part):] if way == 'range' else data


def mirror_model(ways, part, data, maker, sent):
    asked = []
    for url, way in ways:
        again = True
        while again:
            asked.append((url, len(part), LIMITS['mirror_timeout']))
            done, got = site_model(way, part, data)
            if done and got == data:
                return asked, 'mirror', got
            again, part = done and len(part) > 0, b'' if done else got
    kept = len(part) > 0
    while True:
        asked.append((maker, len(part), LIMITS['timeout']))
        done, part = site_model(sent, part, data)
        if done and (part == data or not kept):
            return asked, 'maker' if part == data else 'wrong', part
        kept, part = kept and not done, b'' if done else part


def mirror_lists(draw, where, number, kinds):
    names = ['https://m%d/zig' % at for at in range(next(draw) % 5)]
    state, sent = ('none', 'young', 'old', 'stuck')[number % 4], pick(draw, ('list', 'list', 'error', 'page'))
    kept = ['https://k%d' % at for at in range(1 + next(draw) % 3)] if state in ('young', 'old') else []
    if kept:
        (where / 'zig-mirrors.txt').write_text('\n'.join(kept) + '\n', encoding='ascii')
        os.utime(where / 'zig-mirrors.txt', (NOW - (100 if state == 'young' else 90000),) * 2)
    if state == 'stuck':
        (where / 'zig-mirrors.txt').mkdir()
        kinds |= {'list-stuck'} if sent == 'list' and names else set()
    page = ''.join(name + '\n' for name in names) + 'https://m\u00e9\n' if sent == 'list' else '<html> no list </html>'
    asks = state != 'young'
    used = names if asks and state != 'stuck' and sent == 'list' and names else kept
    kinds |= {'list-' + state} if state != 'stuck' else set()
    kinds |= {'list-bad'} if state == 'old' and used is kept else set()
    kinds |= {'list-odd'} if used is names else set()
    return used, asks, 'error' if sent == 'error' else page.encode('utf-8')


def net_called(space, net, call):
    kept = {key: space[key] for key in ('urllib', 'time', 'random')}
    space['urllib'] = types.SimpleNamespace(error=urllib.error, request=types.SimpleNamespace(
        Request=kept['urllib'].request.Request, urlopen=net.urlopen))
    space['time'] = types.SimpleNamespace(monotonic=lambda: net.clock[0], time=lambda: NOW)
    space['random'] = types.SimpleNamespace(sample=lambda items, count: items[::-1][:count])
    try:
        return called(space['shared_archive'], *call)
    finally:
        space.update(kept)


def mirror_kinds(ways, asked, end, used):
    urls = [url for url, _, _ in asked]
    kinds = {'way-' + way for url, way in ways if url in urls} | {{'maker': 'fallback'}.get(end, end)}
    kinds |= {'order'} if len(used) > 1 else set()
    kinds |= {'resume'} if any(had for _, had, _ in asked) else set()
    kinds |= {'again'} if any(urls.count(url) > 1 for url, _ in ways) else set()
    return kinds | ({'maker-again'} if end == 'maker' and [had for url, had, _ in asked if url == urls[-1]][1:].count(0) else set())


def mirrors(space, draw, where, number):
    fresh(where)
    kinds, name, maker = set(), 'zig-%d.zip' % (next(draw) % 9), 'https://maker/'
    data = bytes(next(draw) % 256 for _ in range(300 + next(draw) % 300))
    digest = hashlib.sha256(data).hexdigest()
    used, asks, page = mirror_lists(draw, where, number, kinds)
    ways = [('%s/%s?source=zig-fetch' % (line, name), pick(draw, WAYS)) for line in reversed(used)]
    part = pick(draw, (b'', b'', data[:150], b'xyz'))
    sent = pick(draw, ('range', 'range', 'drop', 'drop-bad'))
    asked, end, whole = mirror_model(ways, part, data, maker + name, sent)
    kinds |= mirror_kinds(ways, asked, end, used)
    net = Net(dict(ways, **{maker + name: sent, ZIG['mirrors']: page}), data)
    folder, fetch = fresh(where / digest), dict(LIMITS, archives=where.as_posix())
    if part:
        (folder / (name + '.part')).write_bytes(part)
    call = (maker + name, digest, folder, fetch)
    got, stop, _, _ = net_called(space, net, call + (lambda: space['mirrors_of'](ZIG, fetch, name),))
    want = ([(ZIG['mirrors'], 0, LIMITS['mirror_timeout'])] if asks else []) + asked
    wrong = said('%s is not what the maker publishes: its sha256 is %s' % (name, hashlib.sha256(whole).hexdigest()))
    right = (None, wrong) if end == 'wrong' else (folder / name, None)
    faults = [] if (got, stop) == right else ['it gives %r and the stop %r' % (got, stop)]
    faults += [] if net.asked == want else ['it asks for %r, not for %r' % (net.asked, want)]
    files = {key: value for key, value in tree_of(folder).items() if key != 'lock'}
    faults += [] if files == ({} if end == 'wrong' else {name: data}) else [
        'the folder holds %s, not only the right archive' % sorted(files)]
    if end == 'wrong':
        return faults, kinds
    again = called(space['shared_archive'], *call, lambda: 1 // 0)[1]
    return faults + ([] if again is None else ['an archive that is there asks for the mirrors: %s' % again]), kinds


class Ran:
    def __init__(self, stdout):
        self.stdout, self.returncode = stdout, 0


def zig_sample(draw, where, kinds, forced):
    folder = fresh(where / 'zig')
    pinned = {'a': {'sha256': 'a' * 64}, 'b': {'sha256': 'b' * 64}}
    zig = {'folder': folder.as_posix(), 'version': '0.9.%d' % (next(draw) % 3), 'archives': pinned}
    stamp = 'a' if forced else pick(draw, ('none', 'other', 'a', 'b'))
    if stamp != 'none':
        (folder / 'fetched.txt').write_text('c' * 64 if stamp == 'other' else stamp * 64, encoding='utf-8')
    place = 'one' if forced else pick(draw, ('none', 'one', 'one', 'deep'))
    name = pick(draw, ('zig', 'zig.exe'))
    binary = folder / 'zig-x' / name if place == 'one' else folder / 'zig-x' / 'bin' / name
    if place != 'none':
        binary.parent.mkdir(parents=True)
        binary.write_bytes(b'')
    said_version = zig['version'] if next(draw) % 4 and not forced else '0.0.1'
    good = stamp in ('a', 'b') and place == 'one' and said_version == zig['version']
    kinds.add('zig-found' if good else 'zig-none' if stamp == 'none' else 'zig-other' if stamp == 'other'
              else 'zig-place' if place == 'deep' else 'zig-absent' if place == 'none' else 'zig-version')
    return zig, said_version, binary.as_posix() if good else None


def llvm_sample(draw, where, kinds):
    folder = fresh(where / 'llvm')
    llvm = {'folder': folder.as_posix(), 'version': '1', 'archives': {'a': {'sha256': 'a' * 64}}}
    stamp = pick(draw, ('none', 'other', 'a', 'a'))
    if stamp != 'none':
        (folder / 'fetched.txt').write_text('c' * 64 if stamp == 'other' else 'a' * 64, encoding='utf-8')
    has = next(draw) % 4 != 0
    clang = folder / 'clang-x' / 'bin' / pick(draw, ('clang', 'clang.exe'))
    if has:
        clang.parent.mkdir(parents=True)
        clang.write_bytes(b'')
    good = stamp == 'a' and has
    kinds.add('llvm-found' if good else 'llvm-' + ('none' if stamp == 'none' else 'other' if stamp == 'other'
                                                   else 'missing'))
    return llvm, clang.parent.as_posix() if good else None


def found(space, draw, where, number):
    fresh(where)
    kinds, faults = set(), []
    zig, version, want = zig_sample(draw, where, kinds, number == 1)
    space['subprocess'] = type('Fake', (), {'run': staticmethod(lambda *a, **k: Ran(version + '\n'))})
    got, stop, _, _ = called(space['zig_found'], zig)
    space['subprocess'] = __import__('subprocess')
    if (got, stop) != (want, None):
        faults.append('zig_found gives %r and the stop %r, not %r' % (got, stop, want))
    llvm, want = llvm_sample(draw, where, kinds)
    got, stop, _, _ = called(space['llvm_found'], llvm)
    if (got, stop) != (want, None):
        faults.append('llvm_found gives %r and the stop %r, not %r' % (got, stop, want))
    return faults, kinds


RULES = {'archives': archives, 'mirrors': mirrors}
SAMPLES = {'archives': 8, 'mirrors': 12}


def checked(space, rule, seeds, work, first=False):
    reach, failed, ran = {}, 0, 0
    for seed in seeds:
        if first and failed:
            break
        ran += 1
        draw, lines = drawn(seed), []
        for number in range(SAMPLES[rule]):
            faults, kinds = RULES[rule](space, draw, work / ('s%d' % seed) / str(number), number)
            for kind in kinds:
                reach[kind] = reach.get(kind, 0) + 1
            lines += ['sample %d: %s' % (number, fault) for fault in faults]
            if first and faults:
                break
        failed += 1 if lines else 0
        for line in lines:
            print(('seed %d: the %s: %s' % (seed, rule, line)).encode('ascii', 'backslashreplace').decode())
    for kind in sorted(reach):
        print('the reach of %s: %d' % (kind, reach[kind]))
    print('the %s: %d seeds, %d fail' % (rule, ran, failed))


def remembered(path, make):
    try:
        return path.read_text(encoding='utf-8')
    except OSError:
        text = make()
    part = path.with_name('%s.%d.part' % (path.name, os.getpid()))
    part.write_text(text, encoding='utf-8')
    try:
        os.replace(part, path)
    except OSError:
        part.unlink()
    return text


def space_of(text, tools):
    space = {'__name__': 'fetch'}
    exec(compile(text, str(tools / 'fetch.py'), 'exec'), space)
    space['archive_folder'] = lambda fetch: Path(fetch['archives'])
    return space


def ran(text, tools, rule, seeds, work, first):
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        checked(space_of(text, tools), rule, seeds, fresh(work / rule), first)
    return out.getvalue()


def main():
    root, seeds_file, work, rule = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]).resolve(), sys.argv[4]
    seeds = [int(one) for one in seeds_file.read_text(encoding='utf-8').split()]
    tools = (root / '.toolchain' / 'tools').resolve()
    sys.path.insert(0, str(tools))
    __import__('shared')
    source, memo = (tools / 'fetch.py').read_text(encoding='utf-8'), {}
    for number, line in enumerate(sys.stdin, 1):
        mode, text = line.strip(), source
        print('row %d:' % number)
        if mode in CUTS:
            old, new = CUTS[mode]
            if text.count(old) != 1:
                print('the cut %s finds no text of fetch.py to change' % mode)
            text = text.replace(old, new)
        if text not in memo:
            shared = mode not in CUTS and not memo and any(part.startswith('world_') for part in work.parts[-2:])
            key = hashlib.sha256((text + repr(seeds)).encode()).hexdigest()[:16]
            memo[text] = remembered(seeds_file.parent / ('kept_%s_%s.txt' % (rule, key)), lambda: ran(
                text, tools, rule, seeds, work, False)) if shared else ran(text, tools, rule, seeds, work, mode in CUTS)
        print(memo[text], end='')
        print('row %d done' % number, flush=True)


if __name__ == '__main__':
    main()
