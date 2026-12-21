#!/usr/bin/env python3
# two_stage_check.py <program> <work dir> <build dir name> <option>...
# Checks that the program stops when the options given would continue a build made in two stages. Such a
# build kept a second folder beside its build directory, <build dir name>_stage_0, which is made here
# with a file in each folder. The program has to name that folder, say to start fresh, end with another
# exit status than 0 and leave <work dir> as it was. A program that goes on to build is stopped where it
# starts to (build_and_install_run.py).

import os
import shutil
import sys

import build_and_install_run

program, work, name = sys.argv[1:4]
shutil.rmtree(work, ignore_errors=True)
two_stage = os.path.join(work, name + '_stage_0')
for folder in (os.path.join(work, name), two_stage):
    os.makedirs(os.path.join(folder, 'workspace'))
    with open(os.path.join(folder, 'workspace', 'leaf_list'), 'w') as f:
        f.write('l00 a\n')

before = build_and_install_run.listing(work)
lines, went_on, status = build_and_install_run.run_program(
    program, ['-b', os.path.join(work, 'build'), '-i', os.path.join(work, 'install')] + sys.argv[4:])
said = '\n'.join(lines)

failures = []
if went_on:
    failures.append('the program went on to build')
elif status == 0:
    failures.append('the program ended with the exit status 0')
if two_stage not in said:
    failures.append('the program does not name ' + two_stage)
if 'start fresh' not in said:
    failures.append('the program does not say to start fresh')
for path in sorted(set(before) ^ set(build_and_install_run.listing(work))):
    failures.append(('made: ' if path not in before else 'removed: ') + path)

for failure in failures:
    print(failure)
print('%d entries in %s' % (len(before), work))
sys.exit(1 if failures else 0)
