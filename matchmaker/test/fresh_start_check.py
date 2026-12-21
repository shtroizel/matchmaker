#!/usr/bin/env python3
# fresh_start_check.py <build_and_install.py> <root> <work dir> <there | missing>
# Checks what build_and_install.py says when it builds a library from nothing. With a build directory that
# is there, it says that it starts from nothing and removes the directory, and that -r goes on with it,
# before it builds anything of the library, and the directory's files are gone. With no build directory
# it has nothing to remove and says no such line. It builds the base all of data_reader/data/lists, named
# from that directory as it runs there, and its build directory has to keep that base. The run builds
# into <root>, which holds the program already, and is stopped where it starts to build matchable
# (build_and_install_run.py).

import os
import shutil
import sys

import build_and_install_run

script, root, work, scenario = sys.argv[1:5]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
build = os.path.join(work, 'build')
earlier = os.path.join(build, 'workspace', 'leaf_list')
bases = os.path.join(os.path.dirname(os.path.dirname(os.path.realpath(script))), 'matchmaker',
                     'data_reader', 'data', 'lists')
if scenario == 'there':
    os.makedirs(os.path.dirname(earlier))
    with open(earlier, 'w') as f:
        f.write('l00 a\n')

said, reached, _ = build_and_install_run.run(
    script, ['--root=' + root, '--base=all', '-b', build, '-i', os.path.join(work, 'install')], cwd=bases,
    stop_at='matchable')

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
kept = os.path.join(build, 'base')
if not os.path.isfile(kept):
    failures.append('the build directory keeps no base')
else:
    with open(kept, 'rb') as f, open(os.path.join(bases, 'all'), 'rb') as given:
        if f.read() != given.read():
            failures.append(kept + ' is not the base the build was given')

for failure in failures:
    print(failure)
print('%d lines before matchable is built' % len(said))
sys.exit(1 if failures else 0)
