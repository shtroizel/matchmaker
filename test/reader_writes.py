#!/usr/bin/env python3
# reader_writes.py <data reader> <data dir> <datasets dir> <work dir> [argument]...
# Runs the data reader as build_and_install.py runs it, with <work dir>/leaves and <work dir>/arrays as its
# two workspaces and the arguments given after them. Prints how many tasks it ran, and each file it wrote
# with the SHA-256 of its content, by path. Each folder the reader writes anew holds a file of an earlier
# run first, which has to be gone. The reader's own output goes to standard error.

import hashlib
import os
import shutil
import subprocess
import sys

reader, data, datasets, work = sys.argv[1:5]
shutil.rmtree(work, ignore_errors=True)
workspaces = [os.path.join(work, name) for name in ('leaves', 'arrays')]
for earlier in ('leaves/book_vocabulary/Tome/vocabulary',
                'leaves/generated_include/matchmaker/generated_matchables/gone/gone.h',
                'arrays/generated_src/arrays/gone_0.cpp'):
    os.makedirs(os.path.dirname(os.path.join(work, earlier)))
    with open(os.path.join(work, earlier), 'w') as f:
        f.write('of an earlier run\n')

run = subprocess.run([reader, data, datasets] + workspaces + sys.argv[5:], stdout=subprocess.PIPE)
said = run.stdout.decode('latin-1')
sys.stderr.write(said)
if run.returncode != 0:
    sys.exit('the data reader exited with ' + str(run.returncode))

print('%d tasks' % sum(line.startswith('       ------> ') for line in said.splitlines()))
written = sorted(os.path.relpath(os.path.join(folder, name), work)
                 for folder, _, names in os.walk(work) for name in names)
for path in written:
    with open(os.path.join(work, path), 'rb') as f:
        print(hashlib.sha256(f.read()).hexdigest() + '  ' + path)
