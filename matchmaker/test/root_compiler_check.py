#!/usr/bin/env python3
# root_compiler_check.py <build_and_install.py> <root> <toolchain dir> <toolchain name> <option>...
# Checks that a root's program is built by the compiler of the run at hand. The script builds the program
# alone into <root>, which is made anew with the toolchain linked into it under its name
# (toolchain_link.py), with the options given and:
#   -S              the system compiler builds it
#   no -S           the script says that the program was built with another compiler and removes its
#                   build directory, and the toolchain builds the program
#   no -S           the script says no such line, and the program in the build directory is the file it
#                   was
#   -S              the script says the line again, and the system compiler builds the program
# toolchain_check.py tells which compiler built the program, and after each run the program has to start.

import os
import shutil
import subprocess
import sys

script, root, toolchain, toolchain_name = sys.argv[1:5]
options = sys.argv[5:]
here = os.path.dirname(os.path.realpath(__file__))
program = os.path.join(root, 'bin', 'matchmaker')
built = os.path.join(root, 'build', 'matchmaker')
removing = 'the program was built with another compiler: removing ' + os.path.join(root, 'build')
failures = []
shutil.rmtree(root, ignore_errors=True)
subprocess.run([sys.executable, os.path.join(here, 'toolchain_link.py'), toolchain, toolchain_name, root],
               check=True)


def pinned():
    check = [sys.executable, os.path.join(here, 'toolchain_check.py'), toolchain, program]
    return subprocess.run(check, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0


def run(step, compiler, expect_removing, expect_pinned):
    done = subprocess.run([sys.executable, script, '--root=' + root] + compiler + options,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    said = done.stdout.decode('latin-1')
    sys.stderr.write(said)
    if done.returncode != 0:
        failures.append('%s: the script ended with the exit status %d' % (step, done.returncode))
        return
    if (removing in said.splitlines()) != expect_removing:
        failures.append(step + (': the script does not say: ' if expect_removing else
                                ': the script says: ') + removing)
    if pinned() != expect_pinned:
        failures.append(step + ': the program is ' + ('not ' if expect_pinned else '') +
                        'built by the toolchain')
    started = subprocess.run([program, '-n', '-c', 'zzzzzz'], stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT)
    if started.returncode != 0 or b'zzzzzz' not in started.stdout:
        failures.append(step + ': the program does not start')


run('the system compiler first', ['-S'], False, False)
run('the toolchain after the system compiler', [], True, True)
before = os.stat(built).st_mtime_ns if os.path.exists(built) else None
run('the toolchain again', [], False, True)
if before is None or os.stat(built).st_mtime_ns != before:
    failures.append('the toolchain again: the program in the build directory was written again')
run('the system compiler after the toolchain', ['-S'], True, False)

for failure in failures:
    print(failure)
sys.exit(1 if failures else 0)
