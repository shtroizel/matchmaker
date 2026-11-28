#!/usr/bin/env python3
# mini_added_check.py <build dir> <build dir with the word> <word>
# Compares the leaf headers stage 0 wrote for two mini builds whose data differs by one added dictionary
# word. The word moves every term after it one alphabetic index up, and a leaf holds its own words and
# nothing of other words, so the leaf that holds the word is the only header that differs.

import os
import re
import sys

base, added, word = sys.argv[1].rstrip('/'), sys.argv[2].rstrip('/'), sys.argv[3]


def headers(build):
    root = os.path.join(build + '_stage_0', 'workspace', 'generated_include', 'matchmaker',
                        'generated_matchables')
    found = {}
    for leaf in sorted(os.listdir(root)):
        with open(os.path.join(root, leaf, leaf + '.h'), encoding='latin-1') as f:
            found[leaf] = f.read()
    return found


before, after = headers(base), headers(added)
declares = re.compile(r'[(,] esc_' + re.escape(word) + r'[,)]')
holders = [leaf for leaf, text in after.items() if declares.search(text)]
failures = []
if len(holders) != 1:
    failures.append('%d leaves declare %s' % (len(holders), word))
if any(declares.search(text) for text in before.values()):
    failures.append(base + ' already has ' + word)

for leaf in sorted(set(before) | set(after)):
    if leaf in holders:
        continue
    if leaf not in before:
        failures.append('new leaf: ' + leaf)
    elif leaf not in after:
        failures.append('leaf gone: ' + leaf)
    elif before[leaf] != after[leaf]:
        failures.append('leaf changed: ' + leaf)

for failure in failures:
    print(failure)
print('%d leaves, %d unchanged' % (len(after), len([f for f in after if before.get(f) == after[f]])))
sys.exit(1 if failures else 0)
