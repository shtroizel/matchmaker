#!/usr/bin/env python3
# mini_rerun_check.py <log> <build dir> [moved_text | recut | form | removed_word]
# Checks the --time-compiles log of a build that read the data again (-f) on a mini build's build: the
# data reader, whose sources are as they were, wasn't compiled again, matchable wasn't, and no leaf was.
# With the same data the reader writes the same files, so nothing the library embeds is compiled again
# either.
# With moved_text the data has the text of two posts at other locations: their groups of chapters and the
# blocks holding their terms' locations are compiled again, and not the first post's group, the blocks of
# other terms, the arrays the text leaves alone (each term's links among them) or the tables. With recut
# the budget differs, so the units and the tables are compiled again. With form the arrays are in the
# other form, so every source of theirs and the tables are compiled again. With removed_word the data
# lacks a word the build had: the leaf that held it is compiled again and no other leaf, so is a block of
# the ordinal summations, the leaf table and the tables may be, and none of matchmaker's own sources but
# the tables is. A run that compiled nothing wrote no log.

import os
import re
import sys

log, build = sys.argv[1:3]
mode = sys.argv[3] if len(sys.argv) > 3 else 'same'
build = build.rstrip('/')
sources = []
if os.path.exists(log):
    with open(log) as f:
        sources = [re.fullmatch(r'\S+ \S+ (.+)', line).group(1) for line in f.read().splitlines()]

failures = []
for s in sources:
    if '/data_reader/' in s:
        failures.append('the data reader was compiled again: ' + s)
    if s.endswith('/MatchableMaker.cpp'):
        failures.append('matchable was built again: ' + s)
units = [s for s in sources if '/workspace/generated_src/arrays/' in s]
tables = [s for s in sources if s.endswith('/src/arrays.cpp')]
others = [s for s in sources if '/workspace/' in s and s not in units]
if mode == 'removed_word':
    leaves = [s for s in others if re.search(r'/workspace/generated_src/[^/]+\.cpp$', s) and
              not s.endswith('/generated_src/tree_data.cpp')]
    if len(leaves) != 1:
        failures.append('%d leaves were compiled again, not the one that held the word' % len(leaves))
    others = [s for s in others if s not in leaves and not s.endswith('/generated_src/tree_data.cpp')]
for s in others:
    failures.append('compiled again: ' + s)


def compiled(kind):
    return [s for s in units if re.search('/' + kind + r'_\d+\.cpp$', s)]


if mode == 'same':
    for s in units + tables:
        failures.append('compiled again: ' + s)
if mode == 'moved_text':
    for kind in ('chapters', 'locations'):
        if not compiled(kind):
            failures.append('no unit of ' + kind + ' was compiled again')
    untouched = ('as_longest', 'from_longest', 'used_in_book', 'synonyms', 'antonyms', 'embedded')
    for s in [s for kind in untouched for s in compiled(kind)] + tables:
        failures.append('compiled again: ' + s)
    for s in units:
        if s.endswith('/chapters_0.cpp'):
            failures.append('compiled again: ' + s)
    blocks = [n for n in os.listdir(os.path.join(build, 'workspace', 'generated_src', 'arrays'))
              if re.fullmatch(r'locations_\d+\.cpp', n)]
    if len(blocks) > 1 and len(compiled('locations')) == len(blocks):
        failures.append('every block of locations was compiled again')
if mode == 'recut':
    for kind in ('locations', 'synonyms', 'antonyms', 'embedded'):
        if not compiled(kind):
            failures.append('no block of ' + kind + ' was compiled again')
    if not tables:
        failures.append('the tables were not compiled again')
if mode == 'form':
    arrays = os.path.join(build, 'workspace', 'generated_src', 'arrays')
    sources = sorted(n for n in os.listdir(arrays) if n.endswith('.cpp'))
    for n in sources:
        if not any(s.endswith('/arrays/' + n) for s in units):
            failures.append('not compiled again: ' + n)
    if not sources:
        failures.append('no array sources in ' + arrays)
    if not tables:
        failures.append('the tables were not compiled again')
if mode == 'removed_word':
    if not compiled('ordinal_summations'):
        failures.append('no block of ordinal_summations was compiled again')
    src = os.path.join(os.path.dirname(os.path.dirname(os.path.realpath(__file__))), 'src') + os.sep
    for s in sources:
        if os.path.realpath(s).startswith(src) and not s.endswith('/src/arrays.cpp'):
            failures.append('compiled again: ' + s)

for failure in failures:
    print(failure)
print('%d compiles timed' % len(sources))
sys.exit(1 if failures else 0)
