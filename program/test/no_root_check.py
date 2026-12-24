#!/usr/bin/env python3

'''
The program starts in a root alone.

usage: no_root_check.py

Started in a root that holds the program as bin/matchmaker and is the check's to write. Puts the program
into folders of that root that are no bin, as a copy and as a hard link, and starts each several ways.
Every start has to end with 1 and say one line on stderr, that the program lies in no root, whatever its
arguments: the program says it before it reads an option. Nothing may be written. Prints each problem, then
the number of problems.
'''

import os
import shutil
import subprocess
import sys

STARTS = [[], ['-h'], ['--bogus'], ['-n', '-c', 'zzzzzz'], ['-s'], ['--shell-only'], ['--tui-only'],
          ['-l', 'nowhere'], ['--tests'], ['--test'], ['--fill=.'], ['--bake=q'],
          ['--tui-only', '--shell-only']]

root = os.getcwd()
program = os.path.join(root, 'bin', 'matchmaker')
problems = []


def listing():
    found = {}
    for folder, folders, files in os.walk(root):
        for name in folders + files:
            path = os.path.join(folder, name)
            found[path] = os.lstat(path).st_mtime_ns
    return found


def start(exe, arguments):
    env = {key: value for key, value in os.environ.items() if key != 'DISPLAY'}
    return subprocess.run([exe] + arguments, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, env=env, timeout=60)


os.mkdir('copied')
os.mkdir('linked')
loose = [shutil.copy2(program, os.path.join(root, 'copied', 'matchmaker')),
         os.path.join(root, 'linked', 'matchmaker')]
os.link(program, loose[1])

in_a_root = start(program, ['-h'])
if in_a_root.returncode != 0:
    problems.append('the program in its root should say its usage with -h and end with 0, ended with ' +
                    str(in_a_root.returncode))

before = listing()
for exe in loose:
    for arguments in STARTS:
        run = ' '.join([os.path.relpath(exe, root)] + arguments)
        done = start(exe, arguments)
        said = done.stderr.decode(errors='replace')
        print(run + ': ' + str(done.returncode) + ' ' + said, end='' if said.endswith('\n') else '\n')
        if done.returncode != 1:
            problems.append(run + ' should end with 1, ended with ' + str(done.returncode))
        lines = said.splitlines()
        if len(lines) != 1 or not lines[0].startswith('this program lies in no root'):
            problems.append(run + ' should say one line, that the program lies in no root')
        if done.stdout:
            problems.append(run + ' should say nothing on stdout: ' + done.stdout.decode(errors='replace'))
after = listing()
for path in sorted(set(before) | set(after)):
    if before.get(path) != after.get(path):
        problems.append('a program in no root made, changed or removed ' + path)

for problem in problems:
    print(problem)
print(str(len(problems)) + ' problems')
sys.exit(1 if problems else 0)
