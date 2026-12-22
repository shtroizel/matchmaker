#!/usr/bin/env python3
# handover_check.py <build_and_install.py> <work dir> <tests | skipped>
# Checks what build_and_install.py says of the arguments it hands to the program it builds. The run asks
# for a library and takes the pinned toolchain, in a root whose toolchain is a link to a folder that says
# it is whole, and is stopped where it starts to build the program (build_and_install_run.py). Before the
# script says which toolchain it builds with, it has to say that the program reads the arguments once it
# is built and name them on the next line, as a shell reads them: first the ones the script hands over of
# its own, which are the build directory, the install directory, the jobs and the data of its tree as the
# origin of a fill, then every argument it doesn't read, as it was given and in the order given, one the
# program doesn't have and one with spaces among them.
#   tests     the run has no -s: the script hands the tests of its tree over as --tests=<folder>
#   skipped   the run has -s: it hands no tests over
# The pinned toolchain needs cmake 3.21: without it the check ends with 77.

import os
import shlex
import shutil
import subprocess
import sys

import build_and_install_run

script, work, scenario = sys.argv[1:4]
repository = os.path.dirname(os.path.dirname(os.path.realpath(script)))
matchmaker = os.path.join(repository, 'matchmaker')
shutil.rmtree(work, ignore_errors=True)
root = os.path.join(work, 'root')
toolchain = subprocess.run(
    [sys.executable, os.path.join(repository, 'scripts', 'build_toolchain.py'), '-p', '--root=' + root],
    stdout=subprocess.PIPE, stderr=subprocess.STDOUT).stdout.decode('latin-1').strip()
whole = os.path.join(work, 'whole')
os.makedirs(whole)
with open(os.path.join(whole, 'matchmaker_toolchain_complete'), 'w') as f:
    f.write('a toolchain for handover_check.py\n')
os.makedirs(os.path.dirname(toolchain))
os.symlink(whole, toolchain)

build, install = os.path.join(work, 'build'), os.path.join(work, 'install')
unread = ['--base=' + os.path.join(matchmaker, 'data_reader', 'data', 'lists', 'q'), '--export',
          '--leaf-budget=7', '--no-such-option', 'a word and another']
own = ['--build-dir=' + build, '--install-dir=' + install, '--jobs=1',
       '--fill=' + os.path.join(matchmaker, 'data_reader', 'data')]
if scenario == 'tests':
    own.append('--tests=' + os.path.join(matchmaker, 'test'))
said, went_on, _ = build_and_install_run.run(
    script, ['--root=' + root, '-b', build, '-i', install] + unread, pinned=True, tests=scenario == 'tests')
if any('needs cmake 3.21' in line for line in said):
    print('the pinned toolchain needs a newer cmake')
    sys.exit(77)

failures = []
heading = 'the program reads these once it is built:'
compiler = 'building with the pinned toolchain in ' + toolchain
if not went_on:
    failures.append('the script did not go on to build the program')
if compiler not in said:
    failures.append('the script does not say: ' + compiler)
if heading not in said[:-1]:
    failures.append('the script does not say: ' + heading)
else:
    if compiler in said and said.index(compiler) < said.index(heading):
        failures.append('the script names the arguments after it made the toolchain whole')
    handed = shlex.split(said[said.index(heading) + 1])
    if handed[len(handed) - len(unread):] != unread:
        failures.append('the arguments do not end with the ones the script does not read: ' + str(handed))
    elif sorted(handed[:len(handed) - len(unread)]) != sorted(own):
        failures.append('of its own the script hands over %s, not %s'
                        % (sorted(handed[:len(handed) - len(unread)]), sorted(own)))

for failure in failures:
    print(failure)
print('%s: %d problems' % (scenario, len(failures)))
sys.exit(1 if failures else 0)
