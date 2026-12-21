#!/usr/bin/env python3
# no_base_check.py <build_and_install.py> <work dir> <there | missing> <option>...
# Checks that build_and_install.py with the options given, which go on with a build, stops at a build
# directory that keeps no base: one that is there, with a workspace in it, or one that is missing. The
# script has to say that the directory keeps no base and to build from nothing, end with another exit
# status than 0 and leave <work dir> as it was. A script that goes on to build is stopped where it starts
# to (build_and_install_run.py), in a root of its own beside <work dir>.

import os
import shutil
import sys

import build_and_install_run

script, work, scenario = sys.argv[1:4]
options = sys.argv[4:]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
build = os.path.join(work, 'build')
if scenario == 'there':
    os.makedirs(os.path.join(build, 'workspace'))
    with open(os.path.join(build, 'workspace', 'leaf_list'), 'w') as f:
        f.write('l00 a\n')

before = build_and_install_run.listing(work)
lines, went_on, status = build_and_install_run.run(
    script, ['--root=' + work + '_root', '-b', build, '-i', os.path.join(work, 'install')] + options)
said = '\n'.join(lines)

failures = []
if went_on:
    failures.append('the script went on to build')
elif status == 0:
    failures.append('the script ended with the exit status 0')
if build + '/ keeps no base' not in said:
    failures.append('the script does not say that ' + build + ' keeps no base')
if 'build from nothing' not in said:
    failures.append('the script does not say to build from nothing')
for path in sorted(set(before) ^ set(build_and_install_run.listing(work))):
    failures.append(('made: ' if path not in before else 'removed: ') + path)

for failure in failures:
    print(failure)
print('%d entries in %s' % (len(before), work))
sys.exit(1 if failures else 0)
