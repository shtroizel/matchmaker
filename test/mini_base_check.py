#!/usr/bin/env python3
# mini_base_check.py <build dir> <installed library dir> <base file>
# Checks that a mini build keeps the base it was built from: the file base of its build directory and the
# file base it installed beside its library both hold the bytes of the base given.

import os
import sys

build, installed, base = sys.argv[1:4]


def content(path):
    with open(path, 'rb') as f:
        return f.read()


failures = []
for kept in (os.path.join(build, 'base'), os.path.join(installed, 'base')):
    if not os.path.isfile(kept):
        failures.append('no file ' + kept)
    elif content(kept) != content(base):
        failures.append(kept + ' differs from ' + base)

for failure in failures:
    print(failure)
print('the base ' + base)
sys.exit(1 if failures else 0)
