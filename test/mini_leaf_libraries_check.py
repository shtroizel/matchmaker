#!/usr/bin/env python3
# mini_leaf_libraries_check.py <build dir> <install dir>
# Checks the leaf libraries of a mini build: stage 1 links each from the objects stage 0 compiled, so the
# ones it installs are byte for byte the ones stage 0 installed, and its build directory holds no object of
# a leaf.

import os
import re
import sys

build, install = sys.argv[1].rstrip('/'), sys.argv[2].rstrip('/')
stage_0 = os.path.join(build + '_stage_0', 'install', 'lib', 'matchmaker')
stage_1 = os.path.join(install, 'lib', 'matchmaker')
failures = []


def read(path):
    with open(path, 'rb') as f:
        return f.read()


libraries = sorted(n for n in os.listdir(stage_0) if re.fullmatch(r'libmatchmaker_\w+\.so', n))
if not libraries:
    failures.append('no leaf libraries in ' + stage_0)
for name in libraries:
    if not os.path.exists(os.path.join(stage_1, name)):
        failures.append('not installed: ' + name)
    elif read(os.path.join(stage_0, name)) != read(os.path.join(stage_1, name)):
        failures.append('not the library stage 0 built: ' + name)

with open(os.path.join(build + '_stage_0', 'workspace', 'leaf_list'), encoding='latin-1') as f:
    leaves = {line.split(' ')[0] for line in f.read().splitlines() if line}
for directory, _, names in os.walk(build):
    for name in names:
        if name.endswith(('.o', '.obj')) and name.split('.')[0] in leaves:
            failures.append('stage 1 compiled a leaf: ' + os.path.join(directory, name))

for failure in failures:
    print(failure)
print('%d leaf libraries, %d leaves' % (len(libraries), len(leaves)))
sys.exit(1 if failures else 0)
