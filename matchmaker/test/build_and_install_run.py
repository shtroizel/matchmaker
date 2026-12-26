# build_and_install_run.py: for the tests of what build_and_install.py, and the program it builds, say
# before they build a program or a library

import os
import shutil
import signal
import subprocess
import sys


# Runs build_and_install.py with the options given, -j 1 and -s, unless the run is to hand the tests of
# its tree to the program, and with -S, so no toolchain is asked for, unless the run is to take the
# pinned toolchain. A script that goes on to build is stopped, with everything it started, at its first
# line about building what stop_at names: the program, which it builds first, or matchable, which a
# library starts with. A script that starts to build a toolchain is stopped there too. Gives the lines it
# said before that, whether it went on to build, and its exit status
def run(script, options, cwd=None, stop_at='the program', env=None, pinned=False, tests=False):
    command = [sys.executable, '-u', script] + ([] if tests else ['-s']) + ['-j', '1']
    return stopped(command + ([] if pinned else ['-S']) + options, cwd, stop_at, env)


# Runs the program a root holds with the options of a bake given, -j 1 and -S, the way run() runs the
# script: a program that goes on to build a library is stopped where it starts to build matchable, or
# what stop_at names of what it builds after matchable, at the jobs given
def run_program(program, options, cwd=None, env=None, stop_at='matchable', jobs='1'):
    return stopped([program, '-j', jobs, '-S'] + options, cwd, stop_at, env)


# A copy of the program in a root of its own, <work>/root, for a test that fills the root's data or
# needs a root that holds none: gives the copy
def in_own_root(program, work):
    os.makedirs(os.path.join(work, 'root', 'bin'))
    return shutil.copy2(program, os.path.join(work, 'root', 'bin', 'matchmaker'))


def stopped(command, cwd, stop_at, env):
    process = subprocess.Popen(command, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               start_new_session=True)
    said = []
    went_on = False
    for line in process.stdout:
        line = line.decode('latin-1').rstrip('\n')
        if 'build and install ' + stop_at in line or 'building the pinned toolchain ' in line:
            went_on = True
            os.killpg(process.pid, signal.SIGKILL)
            break
        said.append(line)
    process.stdout.close()
    process.wait()
    sys.stderr.write('\n'.join(said) + '\n')
    return said, went_on, process.returncode


# every folder and file under a directory, to tell what a run made or removed
def listing(directory):
    return sorted(os.path.join(folder, entry) for folder, folders, files in os.walk(directory)
                  for entry in folders + files)
