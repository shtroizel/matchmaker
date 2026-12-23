#!/usr/bin/env python3
# program_alone_check.py <build_and_install.py> <root> <work dir> <there | missing>
# Checks that build_and_install.py without --bake builds the program and stops there: with a base's
# folder in the root, made here as <root>/bases/earlier, whose build directory a build from nothing
# removes, or with none. Run in <work dir> on <root>, which holds the program already, the script has to
# say where the program is and that --bake=<base> builds a library, name the basespecs of
# data_reader/data/basespecs, end with the exit status 0 and leave the root's bases and <work dir> as they
# were. A script that goes on to a library is stopped where it starts to (build_and_install_run.py).

import os
import shutil
import sys

import build_and_install_run

script, root, work, scenario = sys.argv[1:5]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
bases = os.path.join(root, 'bases')
earlier = os.path.join(bases, 'earlier')
shutil.rmtree(earlier, ignore_errors=True)
if scenario == 'there':
    os.makedirs(os.path.join(earlier, 'build', 'workspace'))
    for kept in ('basespec', os.path.join('workspace', 'leaf_list')):
        with open(os.path.join(earlier, 'build', kept), 'w') as f:
            f.write('of an earlier build\n')
basespecs = os.path.join(os.path.dirname(os.path.dirname(os.path.realpath(script))), 'matchmaker',
                     'data_reader', 'data', 'basespecs')

before = build_and_install_run.listing(work) + build_and_install_run.listing(bases)
said, went_on, status = build_and_install_run.run(script, ['--root=' + root], cwd=work, stop_at='matchable')

failures = []
if went_on:
    failures.append('the script went on to build a library')
elif status != 0:
    failures.append('the script ended with the exit status %d' % status)
program = os.path.join(root, 'bin', 'matchmaker')
if 'the program is built: ' + program not in said:
    failures.append('the script does not say: the program is built: ' + program)
if not any('--bake=<base> builds a library' in line for line in said):
    failures.append('the script does not say that --bake=<base> builds a library')
named = 'these come with matchmaker: ' + ', '.join(sorted(os.listdir(basespecs)))
if named not in said:
    failures.append('the script does not say: ' + named)
after = build_and_install_run.listing(work) + build_and_install_run.listing(bases)
for path in sorted(set(before) ^ set(after)):
    failures.append(('made: ' if path not in before else 'removed: ') + path)
shutil.rmtree(earlier, ignore_errors=True)

for failure in failures:
    print(failure)
print('%d entries in %s and %s' % (len(before), work, bases))
sys.exit(1 if failures else 0)
