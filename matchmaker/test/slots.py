# slots.py: for the tests of where a bake installs. A base of a root lies in <root>/bases/<list>, the
# base's folder, which holds its build directory, build, the slots A and B, and the file newest: one line
# that names the slot holding the base as it was baked last.

import hashlib
import os


# the slot a base's file newest names, or None for a folder with no such file
def newest(base):
    try:
        with open(os.path.join(base, 'newest')) as f:
            return f.read().rstrip('\n')
    except OSError:
        return None


# the slot a bake installs into after one that installed into the slot given, A when there was none
def other(slot):
    return 'B' if slot == 'A' else 'A'


# each file of a slot by its path from there: the hash of its bytes and the time it was written
def state(base, slot):
    found = {}
    top = os.path.join(base, slot)
    for folder, _, names in os.walk(top):
        for name in names:
            path = os.path.join(folder, name)
            with open(path, 'rb') as f:
                digest = hashlib.sha256(f.read()).hexdigest()
            found[os.path.relpath(path, top)] = (digest, os.stat(path).st_mtime_ns)
    return found


# what is wrong when a slot no longer holds what state() gave of it before, said of the run named
def changes(run, base, slot, before):
    now = state(base, slot)
    differing = sorted(path for path in set(before) | set(now) if before.get(path) != now.get(path))
    if not differing:
        return []
    return ['%s left slot %s with %d files gone, new, or of other bytes or another time, the first %s'
            % (run, slot, len(differing), differing[0])]
