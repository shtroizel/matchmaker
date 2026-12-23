#!/usr/bin/env python3
# reader_writes.py <data reader> <data dir> <datasets dir> <basespec> <work dir> [argument]...
# Runs the data reader as build_and_install.py runs it, with <work dir> as its workspace and the arguments
# given after it. Prints how many tasks it ran and each task in the order it ran, which for the entries of
# the basespec is the order they are read and linked in, and each file it wrote with the SHA-256 of its
# content, by path. Each folder the reader writes anew holds a file of an earlier run first, which has to
# be gone. The line of each task has to end with SUCCESS, however little the task had to read. The
# reader's own output goes to standard error.

import hashlib
import os
import shutil
import subprocess
import sys

reader, data, datasets, basespec_file, work = sys.argv[1:6]
shutil.rmtree(work, ignore_errors=True)
for earlier in ('book_vocabulary/Tome/vocabulary',
                'generated_include/matchmaker/generated_matchables/gone/gone.h',
                'generated_src/arrays/gone_0.cpp'):
    os.makedirs(os.path.dirname(os.path.join(work, earlier)))
    with open(os.path.join(work, earlier), 'w') as f:
        f.write('of an earlier run\n')

run = subprocess.run([reader, data, datasets, basespec_file, work] + sys.argv[6:], stdout=subprocess.PIPE)
said = run.stdout.decode('latin-1')
sys.stderr.write(said)
if run.returncode != 0:
    sys.exit('the data reader exited with ' + str(run.returncode))

tasks = [line for line in said.splitlines() if line.startswith('       ------> ')]
unfinished = [line for line in tasks if not line.endswith('..SUCCESS')]
if unfinished:
    sys.exit('the line of a task has no SUCCESS at its end: ' + unfinished[0].strip())
print('%d tasks' % len(tasks))
for line in tasks:
    print('    ' + line[len('       ------> '):-len('SUCCESS')].rstrip('.'))
written = sorted(os.path.relpath(os.path.join(folder, name), work)
                 for folder, _, names in os.walk(work) for name in names)
for path in written:
    with open(os.path.join(work, path), 'rb') as f:
        print(hashlib.sha256(f.read()).hexdigest() + '  ' + path)
