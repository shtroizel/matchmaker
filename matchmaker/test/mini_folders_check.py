#!/usr/bin/env python3
# mini_folders_check.py <folder> <name>... [-- <folder> <name>...]...
# Checks that a mini build kept to its root, and what lies where in it: each <folder> holds the entries
# named after it and no other. A name with ? after it can be there or not, as the slot B of a base baked
# once.

import os
import sys

failures = []
groups = ' '.join(sys.argv[1:]).split(' -- ')
for group in groups:
    folder, names = group.split(' ')[0], group.split(' ')[1:]
    expected = {name for name in names if not name.endswith('?')}
    allowed = expected | {name[:-1] for name in names if name.endswith('?')}
    found = set(os.listdir(folder)) if os.path.isdir(folder) else set()
    failures += ['%s: missing: %s' % (folder, name) for name in sorted(expected - found)]
    failures += ['%s: not expected: %s' % (folder, name) for name in sorted(found - allowed)]

for failure in failures:
    print(failure)
print('%d folders: %d problems' % (len(groups), len(failures)))
sys.exit(1 if failures else 0)
