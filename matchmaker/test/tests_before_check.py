#!/usr/bin/env python3
# tests_before_check.py <program> <work dir> <tests> <basespec> <data> <passing | failing>
# Checks the tests a bake builds and runs before it builds a library from nothing. A copy of the program,
# in a root of its own under <work dir>, which holds <basespec> as its own basespec q, is given <tests>, a folder
# that holds a CMake project, as --tests=<folder>, fills its root from <data> and bakes q with the
# system's compiler. Its environment names a toolchain file that is no file, which the tests are to be
# built without. It has to say that it builds and runs the tests, build them in the folder test_build
# of the base's build directory, <root>/bases/q/build, and run each but those labeled mini_build: a test
# that ran leaves a file named after it there.
#   passing   the program goes on to build matchable, where it is stopped (build_and_install_run.py)
#   failing   one test fails: the program says that the tests failed, ends with another exit status
#             than 0 and builds nothing of the library

import os
import shutil
import sys

import build_and_install_run

program, work, tests, given_basespec, data, scenario = sys.argv[1:7]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
program = build_and_install_run.in_own_root(program, work)
root = os.path.join(work, 'root')
os.makedirs(os.path.join(root, 'data', 'basespecs'))
shutil.copyfile(given_basespec, os.path.join(root, 'data', 'basespecs', 'q'))
build = os.path.join(root, 'bases', 'q', 'build')
env = dict(os.environ, CMAKE_TOOLCHAIN_FILE=os.path.join(work, 'no_toolchain_file'))
said, went_on, status = build_and_install_run.run_program(
    program, ['--bake=q', '--fill=' + data, '--tests=' + tests], env=env)

failures = []
if not any('build and run the matchmaker tests' in line for line in said):
    failures.append('the program does not say that it builds and runs the tests')
if not os.path.exists(os.path.join(build, 'test_build', 'ran')):
    failures.append('the test ran did not run in ' + os.path.join(build, 'test_build'))
if os.path.exists(os.path.join(build, 'test_build', 'left_out')):
    failures.append('the test left_out, which is labeled mini_build, ran')
if scenario == 'passing':
    if not went_on:
        failures.append('the program did not go on to build matchable')
else:
    if went_on:
        failures.append('the program went on to build matchable')
    elif status == 0:
        failures.append('the program ended with the exit status 0')
    if not any('tests failed' in line for line in said):
        failures.append('the program does not say that the tests failed')

for failure in failures:
    print(failure)
print('%s: %d problems' % (scenario, len(failures)))
sys.exit(1 if failures else 0)
