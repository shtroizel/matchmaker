#!/usr/bin/env python3
# no_base_check.py <build_and_install.py> <work dir> <there | missing> <option>...
# Checks that build_and_install.py with the options given, which go on with a build, stops at a build
# directory that keeps no base: one that is there, with a workspace in it, or one that is missing. The
# script has to say that the directory keeps no base and to build from nothing, end with another exit
# status than 0 and leave <work dir> as it was. A script that goes on to build is stopped, with everything
# it started, at its first line about building matchable. It runs with -S, so no toolchain is asked for.

import os
import shutil
import signal
import subprocess
import sys

script, work, scenario = sys.argv[1:4]
options = sys.argv[4:]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
build = os.path.join(work, 'build')
if scenario == 'there':
    os.makedirs(os.path.join(build, 'workspace'))
    with open(os.path.join(build, 'workspace', 'leaf_list'), 'w') as f:
        f.write('l00 a\n')


def listing():
    return sorted(os.path.join(folder, entry) for folder, folders, files in os.walk(work)
                  for entry in folders + files)


before = listing()
run = subprocess.Popen([sys.executable, '-u', script, '-S', '-s', '-j', '1', '-b', build,
                        '-i', os.path.join(work, 'install')] + options,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, start_new_session=True)
said = ''
went_on = False
for line in run.stdout:
    said += line.decode('latin-1')
    if 'build and install matchable' in said:
        went_on = True
        os.killpg(run.pid, signal.SIGKILL)
        break
run.stdout.close()
run.wait()
sys.stderr.write(said)

failures = []
if went_on:
    failures.append('the script went on to build')
elif run.returncode == 0:
    failures.append('the script ended with the exit status 0')
if build + '/ keeps no base' not in said:
    failures.append('the script does not say that ' + build + ' keeps no base')
if 'build from nothing' not in said:
    failures.append('the script does not say to build from nothing')
for path in sorted(set(before) ^ set(listing())):
    failures.append(('made: ' if path not in before else 'removed: ') + path)

for failure in failures:
    print(failure)
print('%d entries in %s' % (len(before), work))
sys.exit(1 if failures else 0)
