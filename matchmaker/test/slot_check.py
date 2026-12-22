#!/usr/bin/env python3
# slot_check.py <base's folder> <command> [<argument>...]
# Runs the command, a bake of the base, and checks where it installed (slots.py). The bake has to install
# into the slot the file newest didn't name, A when there was no such file, and name that slot in newest,
# which holds the slot's letter and a line's end. The slot it installed into holds about, include and lib,
# with the library in lib/matchmaker, and nothing else. What lies there before the bake, as an earlier
# base leaves it, is gone: the folders 1 and 2 and the file newest of its units, a header, a leaf library
# and a folder of lib that the bake doesn't install, and a file at the slot's top. The slot newest
# named before the bake holds each file it held, with the same bytes and the same time. The base's folder
# holds build, newest and the slots, and nothing else. A command that ends with another exit status than
# 0 is the failure, and nothing else is checked.

import os
import subprocess
import sys

import slots

base, command = sys.argv[1], sys.argv[2:]
before = slots.newest(base)
into = slots.other(before)
held = slots.state(base, before) if before else {}
earlier = (
    '1/leaves', '2/leaves', 'newest', 'include/matchmaker/earlier.h',
    'lib/matchmaker/libmatchmaker_earlier.so', 'lib/earlier/leaves', 'earlier'
)
for path in earlier:
    os.makedirs(os.path.dirname(os.path.join(base, into, path)), exist_ok=True)
    with open(os.path.join(base, into, path), 'w') as f:
        f.write('of an earlier base\n')

sys.stdout.flush()
status = subprocess.run(command).returncode
if status != 0:
    print('the bake ended with the exit status %d' % status)
    sys.exit(1)

failures = []
if slots.newest(base) != into:
    failures.append('newest names %s after a bake that had to install into %s' % (slots.newest(base), into))
else:
    with open(os.path.join(base, 'newest'), 'rb') as f:
        if f.read() != into.encode() + b'\n':
            failures.append('the file newest holds more than the slot\'s letter and a line\'s end')
if before:
    failures += slots.changes('the bake', base, before, held)
slot = os.path.join(base, into)
stayed = [path for path in earlier if os.path.lexists(os.path.join(slot, path))]
if stayed:
    failures.append('slot %s still holds, of an earlier base: %s' % (into, ', '.join(stayed)))
found = sorted(os.listdir(slot)) if os.path.isdir(slot) else []
if found != ['about', 'include', 'lib']:
    failures.append('slot %s holds %s, not about, include and lib' % (into, ', '.join(found) or 'nothing'))
if not os.path.isfile(os.path.join(slot, 'lib', 'matchmaker', 'libmatchmaker.so')):
    failures.append('slot %s holds no lib/matchmaker/libmatchmaker.so' % into)
others = sorted(set(os.listdir(base)) - {'build', 'newest', 'A', 'B'})
if others:
    failures.append('the base\'s folder also holds ' + ', '.join(others))

for failure in failures:
    print(failure)
print('newest was %s and is %s: %d problems' % (before, slots.newest(base), len(failures)))
sys.exit(1 if failures else 0)
