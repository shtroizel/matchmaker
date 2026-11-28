#!/usr/bin/env python3
# mini_leaf_headers_check.py <build dir>
# Checks the leaves of a mini build: a leaf holds its own words and what is known of each alone, so no leaf
# header has a property that links a word to other words (those are in the arrays the stage 1 reader
# writes), and the leaves are stage 0's alone: the stage 1 workspace has no header or source of a leaf.

import os
import re
import sys

build = sys.argv[1].rstrip('/')
stage_0, stage_1 = os.path.join(build + '_stage_0', 'workspace'), os.path.join(build, 'workspace')
headers = os.path.join('generated_include', 'matchmaker', 'generated_matchables')
links = re.compile(r'\b(syn|ant|embedded|definition)\b')
failures = []

leaves = sorted(os.listdir(os.path.join(stage_0, headers)))
if not leaves:
    failures.append('no leaf headers in ' + stage_0)
for leaf in leaves:
    with open(os.path.join(stage_0, headers, leaf, leaf + '.h'), encoding='latin-1') as f:
        if links.search(f.read()):
            failures.append('holds links: ' + leaf)
    if os.path.exists(os.path.join(stage_1, 'generated_src', leaf + '.cpp')):
        failures.append('stage 1 has a source of ' + leaf)
for copied in (headers, os.path.join('generated_include', 'matchmaker', 'generated_symbols')):
    if os.path.exists(os.path.join(stage_1, copied)):
        failures.append('stage 1 has ' + copied)

for failure in failures:
    print(failure)
print('%d leaves' % len(leaves))
sys.exit(1 if failures else 0)
