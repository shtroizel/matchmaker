#!/usr/bin/env python3
# toolchain_place_check.py <build_toolchain.py> <work dir>
# Checks where build_toolchain.py puts a root's toolchain: in <root>/toolchain, under the name of its
# version and settings, and nowhere else. MM_TOOLCHAIN_CACHE and XDG_CACHE_HOME, which named its place
# once, are set to folders of <work dir> throughout and have to be left unmade.
#   -p --root=<root>            prints <root>/toolchain/llvm-<version>-<settings> and makes nothing
#   -p, HOME in <work dir>      prints that folder of the default root, which lies under that home
#   --tarball=<this file>       a build into <root>, which stops at a source that isn't the pinned one:
#                               its first line names the root, it says that it builds into the folder -p
#                               printed, and <root>/toolchain is the one folder it made in <root>

import os
import re
import shutil
import subprocess
import sys

script, work = sys.argv[1:3]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
root = os.path.join(work, 'root')
home = os.path.join(work, 'home')
gone = {'MM_TOOLCHAIN_CACHE': os.path.join(work, 'cache'), 'XDG_CACHE_HOME': os.path.join(work, 'xdg')}
env = dict(os.environ, HOME=home, **gone)
failures = []


def said(*options):
    done = subprocess.run([sys.executable, script] + list(options), env=env, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT)
    sys.stderr.write(done.stdout.decode('latin-1'))
    return done.stdout.decode('latin-1').splitlines(), done.returncode


name = r'llvm-[0-9.]+-[0-9a-f]+'
lines, status = said('-p', '--root=' + root)
printed = lines[0] if lines else ''
if status != 0 or len(lines) != 1 or not re.fullmatch(re.escape(root + '/toolchain/') + name, printed):
    failures.append('-p --root=<root> does not print <root>/toolchain/' + name)
if os.path.exists(root):
    failures.append('-p made the root')

lines, status = said('-p')
default = re.escape(home) + r'/shtroizel(-development/[^/]+)?/toolchain/' + name
if status != 0 or len(lines) != 1 or not re.fullmatch(default, lines[0]):
    failures.append('-p does not print the toolchain of a default root under the home folder')
if os.path.exists(home):
    failures.append('-p made the home folder')

lines, status = said('--tarball=' + os.path.realpath(__file__), '--root=' + root)
if lines[:1] != ['building into ' + root + ': named by --root']:
    failures.append('the first line of a build does not name the root')
if not any(line.startswith('building the pinned toolchain ') and line.endswith(' into ' + printed)
           for line in lines):
    failures.append('the build does not say that it builds into ' + printed)
if status == 0:
    failures.append('a build from another source ended with the exit status 0')
made = sorted(os.listdir(root)) if os.path.isdir(root) else []
if made != ['toolchain']:
    failures.append('the root holds ' + str(made) + ", not ['toolchain']")
for variable, folder in gone.items():
    if os.path.exists(folder):
        failures.append(variable + ' is followed: ' + folder + ' is made')

for failure in failures:
    print(failure)
sys.exit(1 if failures else 0)
