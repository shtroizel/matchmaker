#!/usr/bin/env python3
# mini_list_check.py <build dir> <installed library dir> <list file>
# Checks that a mini build keeps the list it was built from: the file list of its build directory and the
# file list it installed beside its library both hold the bytes of the list given.

import os
import sys

build, installed, list_file = sys.argv[1:4]


def content(path):
    with open(path, 'rb') as f:
        return f.read()


failures = []
for kept in (os.path.join(build, 'list'), os.path.join(installed, 'list')):
    if not os.path.isfile(kept):
        failures.append('no file ' + kept)
    elif content(kept) != content(list_file):
        failures.append(kept + ' differs from ' + list_file)

for failure in failures:
    print(failure)
print('the list ' + list_file)
sys.exit(1 if failures else 0)
