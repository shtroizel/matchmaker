#!/usr/bin/env python3
# program_alone_check.py <build_and_install.py> <root> <work dir> <there | missing>
# Checks that build_and_install.py without -r, -f and --base builds the program and stops there: with a
# build directory of a library that is there, which a build from nothing removes, or with none. Run in
# <work dir> on <root>, which holds the program already, the script has to say where the program is and
# that --base builds a library, name each base of data_reader/data/lists by a path that leads to it from
# there, end with the exit status 0 and leave <work dir> as it was. A script that goes on to a library is
# stopped where it starts to (build_and_install_run.py).

import os
import shutil
import sys

import build_and_install_run

script, root, work, scenario = sys.argv[1:5]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
build = os.path.join(work, 'build')
if scenario == 'there':
    os.makedirs(os.path.join(build, 'workspace'))
    for kept in ('base', os.path.join('workspace', 'leaf_list')):
        with open(os.path.join(build, kept), 'w') as f:
            f.write('of an earlier build\n')
bases = os.path.join(os.path.dirname(os.path.dirname(os.path.realpath(script))), 'matchmaker',
                     'data_reader', 'data', 'lists')

before = build_and_install_run.listing(work)
said, went_on, status = build_and_install_run.run(
    script, ['--root=' + root, '-b', build, '-i', os.path.join(work, 'install')], cwd=work,
    stop_at='matchable')

failures = []
if went_on:
    failures.append('the script went on to build a library')
elif status != 0:
    failures.append('the script ended with the exit status %d' % status)
program = os.path.join(root, 'bin', 'matchmaker')
if 'the program is built: ' + program not in said:
    failures.append('the script does not say: the program is built: ' + program)
if not any('--base=<file> builds a library' in line for line in said):
    failures.append('the script does not say that --base=<file> builds a library')
named = {os.path.realpath(os.path.join(work, line.strip())) for line in said}
for name in sorted(os.listdir(bases)):
    if os.path.realpath(os.path.join(bases, name)) not in named:
        failures.append('the script does not name the base ' + name + ' by a path from ' + work)
for path in sorted(set(before) ^ set(build_and_install_run.listing(work))):
    failures.append(('made: ' if path not in before else 'removed: ') + path)

for failure in failures:
    print(failure)
print('%d entries in %s' % (len(before), work))
sys.exit(1 if failures else 0)
