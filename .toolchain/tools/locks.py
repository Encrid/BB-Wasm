# Copyright (C) 2026 Enkrid
#
# Under the GNU Affero General Public License, version 3 only: see license.
import contextlib
import errno
import os
import sys
import tempfile
import threading
import time
from pathlib import Path

if os.name == 'nt':
    import msvcrt
    import winreg
else:
    import fcntl

HERE = Path(__file__).resolve().parents[2]
WAIT = 0.2
BUSY = (errno.EACCES, errno.EDEADLOCK) if os.name == 'nt' else (errno.EACCES, errno.EAGAIN, errno.EWOULDBLOCK)


def common(root):
    dot = root / '.git'
    if dot.is_dir():
        return dot
    if not dot.is_file() or not dot.read_text(encoding='utf-8').startswith('gitdir:'):
        return None
    own = (root / dot.read_text(encoding='utf-8')[len('gitdir:'):].strip()).resolve()
    link = own / 'commondir'
    return (own / link.read_text(encoding='utf-8').strip()).resolve() if link.is_file() else own


def folder():
    if os.environ.get('MC23T_LOCKS'):
        return Path(os.environ['MC23T_LOCKS'])
    git = common(HERE)
    return (git if git else Path(tempfile.gettempdir())) / 'mc23t-locks'


def took(handle):
    try:
        if os.name == 'nt':
            os.lseek(handle, 0, os.SEEK_SET)
            msvcrt.locking(handle, msvcrt.LK_NBLCK, 1)
        else:
            fcntl.flock(handle, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError as error:
        if error.errno in BUSY:
            return False
        raise
    return True


def gave(handle):
    if os.name == 'nt':
        os.lseek(handle, 0, os.SEEK_SET)
        msvcrt.locking(handle, msvcrt.LK_UNLCK, 1)
    os.close(handle)


def stated_temp():
    if os.name != 'nt':
        return '/tmp'
    with contextlib.suppress(OSError), winreg.OpenKey(winreg.HKEY_CURRENT_USER, 'Environment') as key:
        return os.path.expandvars(winreg.QueryValueEx(key, 'TEMP')[0]) or tempfile.gettempdir()
    return tempfile.gettempdir()


def machine():
    return Path(os.environ.get('MC23T_MACHINE') or stated_temp()) / 'mc23t-locks'


def opened(name, place=None):
    place = place or folder()
    shared_place = place in (folder(), machine())
    place.mkdir(parents=True, exist_ok=True)
    if shared_place:
        with contextlib.suppress(PermissionError):
            place.chmod(0o1777)
    path = place / (name + '.lock')
    try:
        handle = os.open(path, os.O_RDWR)
    except FileNotFoundError:
        handle = os.open(path, os.O_RDWR | os.O_CREAT, 0o666)
    if shared_place:
        with contextlib.suppress(PermissionError):
            path.chmod(0o666)
    return handle


MINE, GUARD, WAITED = {}, threading.Lock(), [0.0]


def mine(name):
    with GUARD:
        return MINE.setdefault(name, threading.Lock())


@contextlib.contextmanager
def held(names, group, place=None):
    taken = []
    try:
        for name in sorted(names):
            inner = mine(name if place is None else str(Path(place) / name))
            inner.acquire()
            taken.append((inner, None))
            handle = opened(name, place)
            try:
                if not took(handle):
                    print('%s: waits for the use %s, which another run holds' % (group, name), flush=True)
                    start = time.monotonic()
                    while not took(handle):
                        time.sleep(WAIT)
                    waited(time.monotonic() - start)
            except BaseException:
                os.close(handle)
                raise
            taken[-1] = (inner, handle)
        yield
    finally:
        for inner, handle in reversed(taken):
            if handle is not None:
                gave(handle)
            inner.release()


def waited(seconds):
    with GUARD:
        WAITED[0] += seconds


def free_one(name, count):
    for at in range(count):
        inner = mine('%s.%d' % (name, at))
        if not inner.acquire(blocking=False):
            continue
        handle = opened('%s.%d' % (name, at), machine())
        try:
            if took(handle):
                return inner, handle
        except BaseException:
            os.close(handle)
            inner.release()
            raise
        os.close(handle)
        inner.release()
    return None


@contextlib.contextmanager
def one_of(name, count, group):
    found, start = free_one(name, count), time.monotonic()
    if not found:
        print('%s: waits for a use %s, which other runs hold' % (group, name), flush=True)
    while not found:
        time.sleep(WAIT)
        found = free_one(name, count)
    if time.monotonic() - start > WAIT:
        waited(time.monotonic() - start)
    try:
        yield
    finally:
        gave(found[1])
        found[0].release()


def main():
    if len(sys.argv) < 4:
        sys.exit('usage: python locks.py <folder> <seconds> <use> ...')
    os.environ['MC23T_LOCKS'] = sys.argv[1]
    names = sys.argv[3:]
    with held(names, 'locks'):
        print('held ' + ' '.join(sorted(names)), flush=True)
        done = threading.Event()
        threading.Thread(target=lambda: (sys.stdin.readline(), done.set()), daemon=True).start()
        done.wait(float(sys.argv[2]))


if __name__ == '__main__':
    main()
