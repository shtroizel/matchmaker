#!/usr/bin/env python3
# matchable_tests_check.py <program> <work dir> <basespec> <data> <jobs> passing
# matchable_tests_check.py <program> <work dir> <basespec> <data> <jobs> failing <cmake> <generator>
#                          <repository>
# Checks matchable's tests in a bake from nothing. A program in a root of its own under <work dir>, which
# holds <basespec> as its own basespec q, fills its root from <data> and bakes q with the system's
# compiler.
#   passing   a copy of <program>: it has to build matchable with its tests from the source it carries,
#             install them beside matchable in the base's build directory, <root>/bases/q/build, run
#             them there, a second time quietly, and go on to the data reader once all passed, where
#             it is stopped
#   failing   a program built from a copy of <repository>'s program and of every file the driver_check
#             beside <program> lists, in which one of matchable's tests fails: the bake has to name
#             that test, say that matchable's tests failed, end with another exit status than 0 and
#             build nothing after matchable: no data reader, no slot and no file newest

import os
import shutil
import subprocess
import sys

import build_and_install_run

program, work, given_basespec, data, jobs, scenario = sys.argv[1:7]
BROKEN = 'currently_set'
READER = 'the data reader'
root = os.path.join(work, 'root')
build = os.path.join(root, 'bases', 'q', 'build')
installed = os.path.join(build, 'matchable_install', 'share', 'matchable', 'test')
failures = []


def run(command):
    done = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if done.returncode != 0:
        print(' '.join(command) + ' ended with ' + str(done.returncode) + ':\n' + done.stdout.decode())
        sys.exit(1)
    return done.stdout.decode()


# a copy of the repository's program and of the engine's source the program carries, in which the test
# BROKEN of matchable fails, built and installed into the root without the terminal windows and the
# window: gives the program
def built_with_a_failing_test(cmake, generator, repository):
    tree = os.path.join(work, 'tree')
    shutil.copytree(os.path.join(repository, 'program'), os.path.join(tree, 'program'),
                    ignore=shutil.ignore_patterns('__pycache__'))
    driver_check = os.path.join(os.path.dirname(os.path.dirname(program)), 'tests', 'tools', 'driver_check')
    for name in run([driver_check, 'list']).splitlines():
        os.makedirs(os.path.dirname(os.path.join(tree, name)), exist_ok=True)
        shutil.copyfile(os.path.join(repository, name), os.path.join(tree, name))
    broken = os.path.join(tree, 'matchable', 'test', 'programs', BROKEN + '.cpp')
    if not os.path.isfile(broken):
        print('the program carries no ' + os.path.relpath(broken, tree) + ' for a bake to build')
        sys.exit(1)
    with open(broken, 'w') as file:
        file.write('int main() { return 1; }\n')
    program_build = os.path.join(work, 'program_build')
    run([cmake, '-S', os.path.join(tree, 'program'), '-B', program_build, '-G', generator,
         '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_INSTALL_PREFIX=' + root, '-Dncurses=OFF', '-Dfltk=OFF',
         '-DCMAKE_DISABLE_FIND_PACKAGE_Curses=ON', '-DCMAKE_DISABLE_FIND_PACKAGE_FLTK=ON'])
    run([cmake, '--build', program_build, '-j', jobs])
    run([cmake, '--install', program_build])
    return os.path.join(root, 'bin', 'matchmaker')


shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
if scenario == 'passing':
    program = build_and_install_run.in_own_root(program, work)
else:
    program = built_with_a_failing_test(*sys.argv[7:10])
os.makedirs(os.path.join(root, 'data', 'basespecs'))
shutil.copyfile(given_basespec, os.path.join(root, 'data', 'basespecs', 'q'))
said, went_on, status = build_and_install_run.run_program(
    program, ['--bake=q', '--fill=' + data], stop_at=READER, jobs=jobs)

if not any('build and install matchable' in line for line in said):
    failures.append('the program does not say that it builds matchable')
if not os.path.isfile(os.path.join(build, 'source', 'matchable', 'test', 'programs', BROKEN + '.cpp')):
    failures.append('the build directory holds no source of matchable\'s test ' + BROKEN)
for name in [os.path.join('bin', 'run_all.sh'), os.path.join('programs', BROKEN),
             os.path.join('modules', 'libdestroy_statics_unit.so')]:
    if not os.path.isfile(os.path.join(installed, name)):
        failures.append('matchable\'s tests are not installed in the build directory: no ' +
                        os.path.join(installed, name))
ran = [line for line in said if line.startswith('running test: "')]
if 'Running all tests:' not in said or 'Running all tests again quietly:' not in said:
    failures.append('matchable\'s tests did not run, and then again quietly')
elif len(ran) < 2 or len(ran) % 2 or 'running test: "%s"' % BROKEN not in ran[:len(ran) // 2]:
    failures.append('%d test runs, where each of matchable\'s tests runs twice and %s is one'
                    % (len(ran), BROKEN))

if scenario == 'passing':
    if 'All tests passed' not in said:
        failures.append('matchable\'s tests did not all pass')
    if not went_on:
        failures.append('the program did not go on to build the data reader, and ended with %s' % status)
else:
    for line in ['2 test run(s) failed:', '    ' + BROKEN, '    %s (quietly)' % BROKEN]:
        if line not in said:
            failures.append('the program does not say: ' + line)
    if not any('matchable\'s build or its tests failed' in line for line in said):
        failures.append('the program does not say that matchable\'s build or its tests failed')
    if went_on:
        failures.append('the program went on to build the data reader')
    elif status == 0:
        failures.append('the program ended with the exit status 0')
    for name in [os.path.join('build', 'data_reader_build'), 'A', 'B', 'newest']:
        if os.path.lexists(os.path.join(root, 'bases', 'q', name)):
            failures.append('the bake left ' + os.path.join(root, 'bases', 'q', name))

for failure in failures:
    print(failure)
print('%s: %d problems' % (scenario, len(failures)))
sys.exit(1 if failures else 0)
