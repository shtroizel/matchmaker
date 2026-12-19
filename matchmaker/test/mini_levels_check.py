#!/usr/bin/env python3
# mini_levels_check.py <build dir> <leaf level> <other level>
# Checks the optimization level a mini build compiles its libraries' sources at, from the compile commands
# Ninja keeps for it: each leaf of the leaf list at the leaf level, every other source of the libraries
# (matchmaker's own, the leaf table and the array units) at the other. A source's level is its command's
# last -O option. A build made without Ninja keeps no such commands, and the check is skipped (exit 77).

import os
import re
import shlex
import shutil
import subprocess
import sys

build, leaf_level, other_level = sys.argv[1].rstrip('/'), sys.argv[2], sys.argv[3]
if not os.path.exists(os.path.join(build, 'build.ninja')):
    print('no build.ninja in %s: built without Ninja, nothing to check' % build)
    sys.exit(77)
ninja = shutil.which('ninja')
if ninja is None:
    sys.exit('no ninja to read the compile commands of ' + build)
commands = subprocess.run([ninja, '-C', build, '-t', 'commands'], stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT).stdout.decode('latin-1')

levels = {}
for line in commands.splitlines():
    words = shlex.split(line)
    if '-c' not in words or words.index('-c') + 1 >= len(words):
        continue
    source = words[words.index('-c') + 1]
    if not os.path.isabs(source):
        source = os.path.join(build, source)
    options = [w for w in words if re.fullmatch(r'-O([0-9sgz]|fast)?', w)]
    levels[os.path.normpath(source)] = options[-1] if options else 'none'

with open(os.path.join(build, 'workspace', 'leaf_list'), encoding='latin-1') as f:
    leaves = [line.split(' ')[0] for line in f.read().splitlines() if line]
leaf_sources = set(os.path.join(build, 'workspace', 'generated_src', leaf + '.cpp') for leaf in leaves)

failures = []
if not leaves:
    failures.append('no leaves in the leaf list')
for source in sorted(leaf_sources - set(levels)):
    failures.append('no compile command for the leaf ' + source)
others = sorted(set(levels) - leaf_sources)
if not others:
    failures.append('no compile command for a source other than a leaf')
for source in sorted(levels):
    expected = leaf_level if source in leaf_sources else other_level
    if levels[source] != expected:
        failures.append('%s at %s, not %s' % (source, levels[source], expected))

for failure in failures[:20]:
    print(failure)
if len(failures) > 20:
    print('and %d more' % (len(failures) - 20))
print('%d leaves, %d other sources' % (len(leaf_sources & set(levels)), len(others)))
sys.exit(1 if failures else 0)
