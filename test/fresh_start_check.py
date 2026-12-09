#!/usr/bin/env python3
# fresh_start_check.py <build_and_install.py> <work dir> <there | missing>
# Checks what build_and_install.py says when it builds from nothing. With a build directory that is there,
# it says that it starts from nothing and removes the directory, and that -r goes on with it, before it
# builds anything, and the directory's files are gone. With no build directory it has nothing to remove
# and says no such line. The run is stopped, with everything it started, at its first line about
# building matchable. It runs with -S, so no toolchain is asked for.

import os
import shutil
import signal
import subprocess
import sys

script, work, scenario = sys.argv[1:4]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
build = os.path.join(work, 'build')
earlier = os.path.join(build, 'workspace', 'leaf_list')
if scenario == 'there':
    os.makedirs(os.path.dirname(earlier))
    with open(earlier, 'w') as f:
        f.write('l00 a\n')

run = subprocess.Popen([sys.executable, '-u', script, '-S', '-s', '-j', '1', '-b', build,
                        '-i', os.path.join(work, 'install')],
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, start_new_session=True)
said = []
reached = False
for line in run.stdout:
    line = line.decode('latin-1').rstrip('\n')
    if 'build and install matchable' in line:
        reached = True
        os.killpg(run.pid, signal.SIGKILL)
        break
    said.append(line)
run.stdout.close()
run.wait()
sys.stderr.write('\n'.join(said) + '\n')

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

for failure in failures:
    print(failure)
print('%d lines before matchable is built' % len(said))
sys.exit(1 if failures else 0)
