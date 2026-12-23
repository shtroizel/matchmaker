#!/usr/bin/env python3
# mini_basespec_check.py <build dir> <installed library dir> <basespec file> Checks that a mini build keeps
# the basespec it was built from: the file basespec of its build directory and the file basespec it
# installed beside its library both hold the bytes of the basespec given.

import os
import sys

build, installed, basespec_file = sys.argv[1:4]


def content(path):
    with open(path, 'rb') as f:
        return f.read()


failures = []
for kept in (os.path.join(build, 'basespec'), os.path.join(installed, 'basespec')):
    if not os.path.isfile(kept):
        failures.append('no file ' + kept)
    elif content(kept) != content(basespec_file):
        failures.append(kept + ' differs from ' + basespec_file)

for failure in failures:
    print(failure)
print('the basespec ' + basespec_file)
sys.exit(1 if failures else 0)
