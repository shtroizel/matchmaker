#!/usr/bin/env python3
# reader_stops_check.py <data reader> <data dir> <datasets dir> <basespec> <work dir>
# Checks that the data reader stops at a task that fails. Its workspace is a folder whose path holds a
# quote, which the assembler can't include a file from, so the first task that writes an array in the
# binary form, the reader's default, can't: the reader has to say so, run no task after it and end with
# another exit status than 0.

import os
import shutil
import subprocess
import sys

reader, data, datasets, basespec_file, work = sys.argv[1:6]
shutil.rmtree(work, ignore_errors=True)
workspace = os.path.join(work, 'a "quoted" workspace')
os.makedirs(workspace)

run = subprocess.run([reader, data, datasets, basespec_file, workspace], stdout=subprocess.PIPE,
                     stderr=subprocess.STDOUT)
said = run.stdout.decode('latin-1')
tasks = [line[len('       ------> '):] for line in said.splitlines() if line.startswith('       ------> ')]

failures = []
if run.returncode == 0:
    failures.append('the reader ended with the exit status 0')
if "the assembler can't include" not in said:
    failures.append('the reader does not say that the assembler can\'t include the file')
if not tasks or not tasks[-1].startswith('saving matchables'):
    failures.append('the last task is not the one that fails: ' + (tasks[-1] if tasks else 'none ran'))

for failure in failures:
    print(failure)
print('%d tasks' % len(tasks))
sys.exit(1 if failures else 0)
