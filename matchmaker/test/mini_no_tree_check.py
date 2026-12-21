#!/usr/bin/env python3
# mini_no_tree_check.py <build dir> <repository>
# Checks that a mini build read the engine's source the program carries, which it writes into
# <build dir>/source, and no source of the repository. Each file of <build dir>/source is the
# repository's, byte for byte, and no file of the build directory names a place in the repository that
# holds source of the engine: the folders that hold nothing else, found from what <build dir>/source
# holds, and each of its files that lies beside something else, like the data and the tests.

import filecmp
import os
import re
import sys

build, repository = sys.argv[1].rstrip('/'), sys.argv[2].rstrip('/')
source = os.path.join(build, 'source')
shared = ('', 'matchmaker', 'matchmaker/data_reader')
failures = []

carried = sorted(os.path.relpath(os.path.join(folder, name), source)
                 for folder, _, names in os.walk(source) for name in names)
if not carried:
    failures.append('no source in ' + source)
for name in carried:
    of_repository = os.path.join(repository, name)
    if not os.path.isfile(of_repository) or not filecmp.cmp(os.path.join(source, name), of_repository,
                                                            shallow=False):
        failures.append('not the file of the repository: ' + os.path.join(source, name))

places = set()
for name in carried:
    parts = name.split(os.sep)
    depth = 1
    while depth < len(parts) and os.sep.join(parts[:depth]) in shared:
        depth += 1
    places.add(os.sep.join(parts[:depth]))
needles = [re.compile(re.escape(os.path.join(tree, place).encode()) + rb'(?![\w.-])')
           for tree in sorted({repository, os.path.realpath(repository)}) for place in sorted(places)]

scanned = 0
for folder, _, names in os.walk(build):
    for name in names:
        path = os.path.join(folder, name)
        if os.path.islink(path) or not os.path.isfile(path):
            continue
        with open(path, 'rb') as f:
            content = f.read()
        scanned += 1
        for needle in needles:
            found = needle.search(content)
            if found is not None:
                failures.append('%s names %s' % (path, found.group(0).decode('latin-1')))
                break

for failure in failures[:20]:
    print(failure)
print('%d files of the source, %d places in the repository, %d files read: %d problems'
      % (len(carried), len(places), scanned, len(failures)))
sys.exit(1 if failures else 0)
