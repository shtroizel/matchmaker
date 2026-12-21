#!/usr/bin/env python3
# base_required_check.py <build_and_install.py> <work dir> <there | missing>
# Checks that build_and_install.py stops when it is to build from nothing and no --base says from what:
# with a build directory that is there, which a build from nothing removes, or with none. Run in
# <work dir>, the script has to say that a build from nothing needs --base, name each base of
# data_reader/bases by a path that leads to it from there, end with another exit status than 0 and leave
# <work dir> as it was. A script that goes on to build is stopped where it starts to
# (build_and_install_run.py).

import os
import shutil
import sys

import build_and_install_run

script, work, scenario = sys.argv[1:4]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
build = os.path.join(work, 'build')
if scenario == 'there':
    os.makedirs(os.path.join(build, 'workspace'))
    for kept in ('base', os.path.join('workspace', 'leaf_list')):
        with open(os.path.join(build, kept), 'w') as f:
            f.write('of an earlier build\n')
bases = os.path.join(os.path.dirname(os.path.dirname(os.path.realpath(script))), 'matchmaker',
                     'data_reader', 'bases')

before = build_and_install_run.listing(work)
said, went_on, status = build_and_install_run.run(
    script, ['-b', build, '-i', os.path.join(work, 'install')], cwd=work)

failures = []
if went_on:
    failures.append('the script went on to build')
elif status == 0:
    failures.append('the script ended with the exit status 0')
if not any('a build from nothing needs --base' in line for line in said):
    failures.append('the script does not say that a build from nothing needs --base')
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
