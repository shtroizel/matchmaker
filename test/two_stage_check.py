#!/usr/bin/env python3
# two_stage_check.py <build_and_install.py> <work dir> <build dir name> <option>...
# Checks that build_and_install.py stops when the options given would continue a build made in two stages.
# Such a build kept a second folder beside its build directory, <build dir name>_stage_0, which is made
# here with a file in each folder. The script has to name that folder, say to start fresh, end with
# another exit status than 0 and leave <work dir> as it was. It runs with -S, so no toolchain is asked for.

import os
import shutil
import subprocess
import sys

script, work, name = sys.argv[1:4]
shutil.rmtree(work, ignore_errors=True)
two_stage = os.path.join(work, name + '_stage_0')
for folder in (os.path.join(work, name), two_stage):
    os.makedirs(os.path.join(folder, 'workspace'))
    with open(os.path.join(folder, 'workspace', 'leaf_list'), 'w') as f:
        f.write('l00 a\n')


def listing():
    return sorted(os.path.join(folder, entry) for folder, folders, files in os.walk(work)
                  for entry in folders + files)


before = listing()
run = subprocess.run([sys.executable, script, '-S', '-s', '-j', '1', '-b', os.path.join(work, 'build'),
                      '-i', os.path.join(work, 'install')] + sys.argv[4:],
                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
said = run.stdout.decode('latin-1')
sys.stderr.write(said)

failures = []
if run.returncode == 0:
    failures.append('the script ended with the exit status 0')
if two_stage not in said:
    failures.append('the script does not name ' + two_stage)
if 'start fresh' not in said:
    failures.append('the script does not say to start fresh')
for path in sorted(set(before) ^ set(listing())):
    failures.append(('made: ' if path not in before else 'removed: ') + path)

for failure in failures:
    print(failure)
print('%d entries in %s' % (len(before), work))
sys.exit(1 if failures else 0)
