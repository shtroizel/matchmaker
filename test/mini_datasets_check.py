#!/usr/bin/env python3
# mini_datasets_check.py <build dir> <expected datasets dir>
# Checks the datasets a mini build wrote from its data: the datasets folder of the stage 0 workspace holds
# a file for each expected dataset and no other, each byte for byte the expected one.

import os
import sys

build, expected_dir = sys.argv[1].rstrip('/'), sys.argv[2]
datasets = os.path.join(build + '_stage_0', 'workspace', 'datasets')
if not os.path.isdir(datasets):
    sys.exit('no datasets folder: ' + datasets)


def content(folder, name):
    with open(os.path.join(folder, name), 'rb') as f:
        return f.read()


expected, written = set(os.listdir(expected_dir)), set(os.listdir(datasets))
failures = ['missing: ' + name for name in sorted(expected - written)]
failures += ['not expected: ' + name for name in sorted(written - expected)]
failures += ['differs from the expected dataset: ' + name for name in sorted(expected & written)
             if content(datasets, name) != content(expected_dir, name)]

for failure in failures:
    print(failure)
print('%d datasets' % len(written))
sys.exit(1 if failures else 0)
