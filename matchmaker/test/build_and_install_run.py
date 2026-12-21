# build_and_install_run.py: for the tests of what build_and_install.py says before it builds a program or a
# library

import os
import signal
import subprocess
import sys


# Runs build_and_install.py with the options given, -s and -j 1, and with -S, so no toolchain is asked
# for, unless the run is to take the pinned toolchain. A script that goes on to build is stopped, with
# everything it started, at its first line about building what stop_at names: the program, which it
# builds first, or matchable, which a library starts with. A script that starts to build a toolchain is
# stopped there too. Gives the lines it said before that, whether it went on to build, and its exit status
def run(script, options, cwd=None, stop_at='the program', env=None, pinned=False):
    command = [sys.executable, '-u', script, '-s', '-j', '1'] + ([] if pinned else ['-S']) + options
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
