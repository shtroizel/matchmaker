#!/usr/bin/env python3
# own_argument_check.py <build_and_install.py> <work dir> <scenario>
# Checks that build_and_install.py reads each option as an argument of its own, as the program it builds
# does. An argument of one hyphen and several letters is refused before the script builds anything: it
# says one line that names the argument, ends with the exit status 2 and makes no root. A letter that
# takes a value keeps it at once or as the next argument. A run that goes on to build is stopped where it
# starts to build the program (build_and_install_run.py).
#   bake_letters         --bake=q -re: two letters the program reads
#   bake_then_own        --bake=q -rS: a letter the program reads, then one of the script's
#   own_then_bake        --bake=q -Sr: one of the script's, then a letter the program reads
#   own_letters          -Sd: two of the script's
#   letter_then_valued   -dj14: one of the script's, then one with its value
#   no_bake              -re with no library asked for
#   word                 --bake=q -geometry 1x1: a word after one hyphen
#   value_at_once        -j0: read as the jobs, which have to be 1 at least
#   value_next           -j 0: the same
#   define_at_once       -DX=Y -j0: -D keeps its value at once, and the jobs are read after it

import os
import shutil
import sys

import build_and_install_run

script, work, scenario = sys.argv[1:4]
REFUSED = {
    'bake_letters': (['--bake=q', '-re'], '-re'),
    'bake_then_own': (['--bake=q', '-rS'], '-rS'),
    'own_then_bake': (['--bake=q', '-Sr'], '-Sr'),
    'own_letters': (['-Sd'], '-Sd'),
    'letter_then_valued': (['-dj14'], '-dj14'),
    'no_bake': (['-re'], '-re'),
    'word': (['--bake=q', '-geometry', '1x1'], '-geometry'),
}
READ = {
    'value_at_once': ['-j0'],
    'value_next': ['-j', '0'],
    'define_at_once': ['-DX=Y', '-j0'],
}
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
root = os.path.join(work, 'root')

if scenario in REFUSED:
    options, argument = REFUSED[scenario]
    line = argument + ': each option is an argument of its own, as in -r -f'
else:
    options = READ[scenario]
    line = '--jobs must be a whole number of at least 1'
said, went_on, status = build_and_install_run.run(script, ['--root=' + root] + options)

failures = []
if went_on:
    failures.append('the script went on to build the program')
elif status != 2:
    failures.append('the exit status is %d, not 2' % status)
if said != [line]:
    failures.append('the script does not say this line alone: ' + line)
if os.path.lexists(root):
    failures.append('the script made the root')

for failure in failures:
    print(failure)
print('%s: %d problems' % (scenario, len(failures)))
sys.exit(1 if failures else 0)
