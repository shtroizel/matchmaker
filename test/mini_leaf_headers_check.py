#!/usr/bin/env python3
# mini_leaf_headers_check.py <build dir>
# Checks the leaf headers of a mini build: a leaf holds its own words and what is known of each alone, so
# stage 1 compiles every header as the stage 0 reader wrote it, and none has a property that links a word
# to other words (those are in the arrays the stage 1 reader writes).

import os
import re
import sys

build = sys.argv[1].rstrip('/')


def headers(stage_build):
    root = os.path.join(stage_build, 'workspace', 'generated_include', 'matchmaker',
                        'generated_matchables')
    found = {}
    for leaf in sorted(os.listdir(root)):
        with open(os.path.join(root, leaf, leaf + '.h'), encoding='latin-1') as f:
            found[leaf] = f.read()
    return found


stage_0, stage_1 = headers(build + '_stage_0'), headers(build)
links = re.compile(r'\b(syn|ant|embedded|definition)\b')
failures = []
if not stage_1:
    failures.append('no leaf headers in ' + build)
for leaf in sorted(set(stage_0) | set(stage_1)):
    if leaf not in stage_0:
        failures.append('only in stage 1: ' + leaf)
    elif leaf not in stage_1:
        failures.append('only in stage 0: ' + leaf)
    elif stage_0[leaf] != stage_1[leaf]:
        failures.append('stage 1 changed: ' + leaf)
    if links.search(stage_1.get(leaf, '')):
        failures.append('holds links: ' + leaf)

for failure in failures:
    print(failure)
print('%d leaves' % len(stage_1))
sys.exit(1 if failures else 0)
