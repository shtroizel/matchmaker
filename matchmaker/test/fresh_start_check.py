#!/usr/bin/env python3
# fresh_start_check.py <build_and_install.py> <root> <there | missing>
# Checks what build_and_install.py says when it builds a library from nothing, here the basespec all with
# --bake=all. With a build directory that is there, <root>/bases/all/build, it says that it starts from
# nothing and removes the directory, and that -r goes on with it, before it builds anything of the
# library, and the directory's files are gone. With no build directory it has nothing to remove and says
# no such line. The root's data comes from the fill of data_reader/data the script asks for, and the
# build directory has to keep the basespec all of that folder's basespecs. The run builds into <root>, which
# holds the program already, and is stopped where it starts to build matchable
# (build_and_install_run.py).

import os
import shutil
import sys

import build_and_install_run

script, root, scenario = sys.argv[1:4]
build = os.path.join(root, 'bases', 'all', 'build')
shutil.rmtree(os.path.dirname(build), ignore_errors=True)
earlier = os.path.join(build, 'workspace', 'leaf_list')
basespecs = os.path.join(os.path.dirname(os.path.dirname(os.path.realpath(script))), 'matchmaker',
                     'data_reader', 'data', 'basespecs')
if scenario == 'there':
    os.makedirs(os.path.dirname(earlier))
    with open(earlier, 'w') as f:
        f.write('l00 a\n')

said, reached, _ = build_and_install_run.run(
    script, ['--root=' + root, '--bake=all'], stop_at='matchable')

expected = 'starting from nothing, removing ' + build + '/; -r goes on with it'
failures = []
if not reached:
    failures.append('the script did not get to building matchable')
if scenario == 'there':
    if expected not in said:
        failures.append('the script does not say: ' + expected)
    if os.path.exists(earlier):
        failures.append('the earlier build directory was not removed: ' + earlier + ' is there')
elif any('starting from nothing' in line for line in said):
    failures.append('the script says that it removes a build directory that is not there')
if any('build and run the matchmaker tests' in line for line in said):
    failures.append('the run, which has -s, builds the tests')
kept = os.path.join(build, 'basespec')
if not os.path.isfile(kept):
    failures.append('the build directory keeps no basespec')
else:
    with open(kept, 'rb') as f, open(os.path.join(basespecs, 'all'), 'rb') as given:
        if f.read() != given.read():
            failures.append(kept + ' is not the basespec all of ' + basespecs)

for failure in failures:
    print(failure)
print('%d lines before matchable is built' % len(said))
sys.exit(1 if failures else 0)
