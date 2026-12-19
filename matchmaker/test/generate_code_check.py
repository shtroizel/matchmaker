#!/usr/bin/env python3
# generate_code_check.py <generate_code.py> <work dir>
# Checks what generate_code.py removes and keeps in a workspace that an earlier run filled. The source and
# the symbols header of a leaf that is no longer listed go. What the data reader wrote beside them stays:
# the generated arrays, a folder among the leaves' sources, and a leaf header. Each listed leaf gets
# its source and its symbols header, and the leaf table is written. A run for the leaf table alone (-p)
# leaves its two files as they are when the leaf list is the same, so nothing is compiled for it, and
# writes them for another leaf list.

import os
import shutil
import subprocess
import sys

script, work = sys.argv[1:3]
shutil.rmtree(work, ignore_errors=True)
symbols = os.path.join('generated_include', 'matchmaker', 'generated_symbols')
kept = [os.path.join('generated_src', 'arrays', 'as_longest_0.cpp'),
        os.path.join('generated_src', 'arrays', 'form'),
        os.path.join('generated_include', 'matchmaker', 'generated_matchables', 'l00', 'l00.h')]
gone = [os.path.join('generated_src', 'l99.cpp'), os.path.join(symbols, 'l99', 'l99.h')]
for path in kept + gone:
    os.makedirs(os.path.dirname(os.path.join(work, path)), exist_ok=True)
    with open(os.path.join(work, path), 'w') as f:
        f.write('of an earlier run: ' + path + '\n')
leaf_list = os.path.join(work, 'leaf_list')
with open(leaf_list, 'w') as f:
    f.write('l00 a\nl01 m\n')

run = subprocess.run([sys.executable, script, '-w', work, '-l', leaf_list])

failures = []
if run.returncode != 0:
    failures.append('generate_code.py exited with ' + str(run.returncode))
for path in kept:
    if not os.path.exists(os.path.join(work, path)):
        failures.append('removed: ' + path)
    else:
        with open(os.path.join(work, path)) as f:
            if f.read() != 'of an earlier run: ' + path + '\n':
                failures.append('written again: ' + path)
for path in gone:
    if os.path.exists(os.path.join(work, path)):
        failures.append('still there: ' + path)
written = [os.path.join('generated_src', 'tree_data.cpp'), 'tree.cmake']
for leaf in ('l00', 'l01'):
    written += [os.path.join('generated_src', leaf + '.cpp'), os.path.join(symbols, leaf, leaf + '.h')]
for path in written:
    if not os.path.exists(os.path.join(work, path)):
        failures.append('not written: ' + path)

table = [os.path.join(work, 'generated_src', 'tree_data.cpp'), os.path.join(work, 'tree.cmake')]
earlier = 10 ** 18
for path in table:
    os.utime(path, ns=(earlier, earlier))
subprocess.run([sys.executable, script, '-p', '-w', work, '-l', leaf_list])
for path in table:
    if os.stat(path).st_mtime_ns != earlier:
        failures.append('written again for the same leaf list: ' + path)
with open(leaf_list, 'a') as f:
    f.write('l02 t\n')
subprocess.run([sys.executable, script, '-p', '-w', work, '-l', leaf_list])
for path in table:
    with open(path) as f:
        if 'l02' not in f.read():
            failures.append('not written for another leaf list: ' + path)

for failure in failures:
    print(failure)
print('%d kept, %d gone, %d written' % (len(kept), len(gone), len(written)))
sys.exit(1 if failures else 0)
