#!/usr/bin/env python3
# mini_folders_check.py <folder> <name>...
# Checks that a mini build kept to its build directory and its install directory: <folder>, which was
# given to it for both, holds the entries named and no other.

import os
import sys

folder, expected = sys.argv[1], set(sys.argv[2:])
found = set(os.listdir(folder))
failures = ['missing: ' + name for name in sorted(expected - found)]
failures += ['not expected: ' + name for name in sorted(found - expected)]

for failure in failures:
    print(failure)
print('%d entries in %s' % (len(found), folder))
sys.exit(1 if failures else 0)
