#!/usr/bin/env python3
# no_basespec_check.py <program> <work dir> <there | missing> <option>...
# Checks that the program with --bake=q and the options given, which go on with a build, stops at a
# build directory that keeps no basespec: one that is there, with a workspace in it, or one that is missing.
# A copy of the program lies in a root of its own under <work dir>, so the build directory is
# <root>/bases/q/build. The program has to say that the directory keeps no basespec and that --bake=q alone
# builds from nothing, end with another exit status than 0 and leave <work dir> as it was. A program
# that goes on to build is stopped where it starts to (build_and_install_run.py).

import os
import shutil
import sys

import build_and_install_run

program, work, scenario = sys.argv[1:4]
options = sys.argv[4:]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
program = build_and_install_run.in_own_root(program, work)
build = os.path.join(work, 'root', 'bases', 'q', 'build')
if scenario == 'there':
    os.makedirs(os.path.join(build, 'workspace'))
    with open(os.path.join(build, 'workspace', 'leaf_list'), 'w') as f:
        f.write('l00 a\n')

before = build_and_install_run.listing(work)
lines, went_on, status = build_and_install_run.run_program(program, ['--bake=q'] + options)
said = '\n'.join(lines)

failures = []
if went_on:
    failures.append('the program went on to build')
elif status == 0:
    failures.append('the program ended with the exit status 0')
if build + '/ keeps no basespec' not in said:
    failures.append('the program does not say that ' + build + ' keeps no basespec')
if '--bake=q alone builds from nothing' not in said:
    failures.append('the program does not say that --bake=q alone builds from nothing')
for path in sorted(set(before) ^ set(build_and_install_run.listing(work))):
    failures.append(('made: ' if path not in before else 'removed: ') + path)

for failure in failures:
    print(failure)
print('%d entries in %s' % (len(before), work))
sys.exit(1 if failures else 0)
