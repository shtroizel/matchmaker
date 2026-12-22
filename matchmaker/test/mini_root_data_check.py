#!/usr/bin/env python3
# mini_root_data_check.py <root> <origin> <build dir>
# Checks that a mini build read the data of its root and not the origin a fill took it from: <root>/data
# has a file for each file of <origin>, the data reader's build was given <root>/data as the data's
# folder, and no file of <build dir> names <origin>. The root's data holds names that begin with a dot
# (left_over.cmake), which are no data: the data the build unpacked and read holds none.

import os
import re
import sys

root, origin, build = (os.path.realpath(path) for path in sys.argv[1:4])
data = os.path.join(root, 'data')
failures = []

names = sorted(os.path.relpath(os.path.join(folder, name), origin)
               for folder, _, names in os.walk(origin) for name in names)
if not names:
    failures.append('no file in ' + origin)
for name in names:
    if not os.path.isfile(os.path.join(data, name)):
        failures.append('the root has no ' + os.path.join('data', name))

cache = os.path.join(build, 'data_reader_build', 'CMakeCache.txt')
given = None
if os.path.isfile(cache):
    with open(cache) as f:
        given = re.search(r'^DATA:\w+=(.*)$', f.read(), re.M)
if given is None:
    failures.append('the data reader\'s build names no folder of data in ' + cache)
elif os.path.realpath(given.group(1)) != data:
    failures.append('the data reader\'s build was given %s, not %s' % (given.group(1), data))

if not any(name.startswith('.') for _, _, files in os.walk(data) for name in files):
    failures.append('the root\'s data holds no name that begins with a dot, so the check finds nothing')
read = os.path.join(build, 'data_reader_install', 'share', 'matchmaker', 'data_reader', 'data')
if not os.path.isdir(read):
    failures.append('the build unpacked no data into ' + read)
for folder, folders, files in os.walk(read):
    for name in folders + files:
        if name.startswith('.'):
            failures.append('the build read a name that begins with a dot: ' + os.path.join(folder, name))

needles = [re.compile(re.escape(path.encode()) + rb'(?![\w.-])')
           for path in sorted({origin, os.path.abspath(sys.argv[2])})]
scanned = 0
for folder, _, files in os.walk(build):
    for name in files:
        path = os.path.join(folder, name)
        if os.path.islink(path) or not os.path.isfile(path):
            continue
        with open(path, 'rb') as f:
            content = f.read()
        scanned += 1
        if any(needle.search(content) for needle in needles):
            failures.append(path + ' names the origin')

for failure in failures[:20]:
    print(failure)
print('%d files of the origin, %d files read: %d problems' % (len(names), scanned, len(failures)))
sys.exit(1 if failures else 0)
