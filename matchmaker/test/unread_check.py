#!/usr/bin/env python3
# unread_check.py <build_and_install.py> <work dir> <scenario>
# Checks what build_and_install.py does with an argument it doesn't read itself when no library is asked
# for. It starts the program for a library alone, so nothing would read such an argument: the script
# names what it was given in one line, names the basespecs that come with matchmaker, ends with the exit
# status 2 and makes no root. A run that goes on to build is stopped where it starts to build the
# program (build_and_install_run.py).
#   mistyped   --bak=q, a --bake with a letter missing
#   several    --export --leaf-budget=7 'a word and another': named in the order given, as a shell reads
#              them
#   fill       --fill=<folder>, which the program reads with a library's build or started by hand
#   alone      the script's own options and nothing else: the script goes on to build the program

import os
import shlex
import shutil
import sys

import build_and_install_run

script, work, scenario = sys.argv[1:4]
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
root = os.path.join(work, 'root')
GIVEN = {
    'mistyped': ['--bak=q'],
    'several': ['--export', '--leaf-budget=7', 'a word and another'],
    'fill': ['--fill=' + work],
    'alone': [],
}
given = GIVEN[scenario]
said, went_on, status = build_and_install_run.run(script, ['--root=' + root] + given)

failures = []
if scenario == 'alone':
    if not went_on:
        failures.append('the script did not go on to build the program')
else:
    line = 'no library is asked for (--bake=<base>), so nothing reads: ' + shlex.join(given)
    if went_on:
        failures.append('the script went on to build the program')
    elif status != 2:
        failures.append('the exit status is %d, not 2' % status)
    if said[:1] != [line]:
        failures.append('the first line is not: ' + line)
    if len(said) != 2 or not said[1].startswith('these come with matchmaker: '):
        failures.append('the basespecs that come with matchmaker are not the second and last line')
    if os.path.lexists(root):
        failures.append('the script made the root')

for failure in failures:
    print(failure)
print('%s: %d problems' % (scenario, len(failures)))
sys.exit(1 if failures else 0)
