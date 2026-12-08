#!/usr/bin/env python3
# mini_leaf_headers_check.py <build dir>
# Checks the leaves of a mini build: a leaf holds its own words and what is known of each alone, so no leaf
# header has a property that links a word to other words (those are in the generated arrays).

import os
import re
import sys

build = sys.argv[1].rstrip('/')
headers = os.path.join(build, 'workspace', 'generated_include', 'matchmaker', 'generated_matchables')
links = re.compile(r'\b(syn|ant|embedded|definition)\b')
failures = []

leaves = sorted(os.listdir(headers))
if not leaves:
    failures.append('no leaf headers in ' + headers)
for leaf in leaves:
    with open(os.path.join(headers, leaf, leaf + '.h'), encoding='latin-1') as f:
        if links.search(f.read()):
            failures.append('holds links: ' + leaf)

for failure in failures:
    print(failure)
print('%d leaves' % len(leaves))
sys.exit(1 if failures else 0)
