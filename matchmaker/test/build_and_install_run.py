# build_and_install_run.py: for the tests of what build_and_install.py says before it builds a program or a
# library

import os
import signal
import subprocess
import sys


# Runs build_and_install.py with the options given and -S, so no toolchain is asked for, -s and -j 1. A
# script that goes on to build is stopped, with everything it started, at its first line about building
# what stop_at names: the program, which it builds first, or matchable, which a library starts with.
# Gives the lines it said before that, whether it went on to build, and its exit status
def run(script, options, cwd=None, stop_at='the program', env=None):
    command = [sys.executable, '-u', script, '-S', '-s', '-j', '1'] + options
    process = subprocess.Popen(command, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               start_new_session=True)
    said = []
    went_on = False
    for line in process.stdout:
        line = line.decode('latin-1').rstrip('\n')
        if 'build and install ' + stop_at in line:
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
