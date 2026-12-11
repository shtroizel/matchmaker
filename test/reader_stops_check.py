#!/usr/bin/env python3
# reader_stops_check.py <data reader> <data dir> <datasets dir> <base> <work dir>
# Checks that the data reader stops at a task that fails. A folder is where ordinal_summation.h is to be
# written, so the task that writes it can't: the reader has to say so, run no task after it and end with
# another exit status than 0.

import os
import shutil
import subprocess
import sys

reader, data, datasets, base, work = sys.argv[1:6]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(os.path.join(work, 'generated_include', 'matchmaker', 'ordinal_summation.h'))

run = subprocess.run([reader, data, datasets, base, work], stdout=subprocess.PIPE,
                     stderr=subprocess.STDOUT)
said = run.stdout.decode('latin-1')
tasks = [line[len('       ------> '):] for line in said.splitlines() if line.startswith('       ------> ')]

failures = []
if run.returncode == 0:
    failures.append('the reader ended with the exit status 0')
if 'failed to open' not in said:
    failures.append('the reader does not say that it failed to open the file')
if not tasks or not tasks[-1].startswith('generating ordinal_summation.h'):
    failures.append('the last task is not the one that fails: ' + (tasks[-1] if tasks else 'none ran'))

for failure in failures:
    print(failure)
print('%d tasks' % len(tasks))
sys.exit(1 if failures else 0)
