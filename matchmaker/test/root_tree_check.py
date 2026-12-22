#!/usr/bin/env python3
# root_tree_check.py <build_and_install.py> <repository> <folder> <option>...
# Checks that a root's program is built from the source tree of the run at hand. The script builds the
# program alone into <folder>/root, which is made anew, with the options given. The build directory's
# cmake cache keeps the tree it was made from, and the check writes another folder there, as another
# tree's build would have left it:
#   a folder that isn't there   a tree that was moved: the script says that another source tree built
#                               the program and removes its build directory
#   the cache as that run left  the script says no such line, and the program in the build directory is
#                               the file it was
#   a folder that is there      a second tree: the script says the line again
# After each run the cache names <repository>/program and the program has to start.

import os
import shutil
import subprocess
import sys

script, repository, folder = sys.argv[1:4]
options = sys.argv[4:]
tree = os.path.join(repository, 'program')
root = os.path.join(folder, 'root')
program = os.path.join(root, 'bin', 'matchmaker')
cache = os.path.join(root, 'build', 'CMakeCache.txt')
built = os.path.join(root, 'build', 'matchmaker')
removing = 'the program was built from another source tree: removing ' + os.path.join(root, 'build')
kept_as = 'CMAKE_HOME_DIRECTORY:INTERNAL='
failures = []
shutil.rmtree(folder, ignore_errors=True)


# the source tree the build directory's cache names, or None
def cached_tree():
    try:
        with open(cache) as f:
            for line in f:
                if line.startswith(kept_as):
                    return line[len(kept_as):].rstrip('\n')
    except OSError:
        pass
    return None


def name_tree(other):
    try:
        with open(cache) as f:
            lines = f.readlines()
    except OSError:
        failures.append('the build directory holds no cmake cache: ' + cache)
        return
    with open(cache, 'w') as f:
        f.writelines(kept_as + other + '\n' if line.startswith(kept_as) else line for line in lines)


# when the program in the build directory was written, or None
def written():
    return os.stat(built).st_mtime_ns if os.path.exists(built) else None


def run(step, expect_removing):
    done = subprocess.run([sys.executable, script, '--root=' + root] + options, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT)
    said = done.stdout.decode('latin-1')
    sys.stderr.write(said)
    if done.returncode != 0:
        failures.append('%s: the script ended with the exit status %d' % (step, done.returncode))
        return
    if (removing in said.splitlines()) != expect_removing:
        failures.append(step + (': the script does not say: ' if expect_removing else
                                ': the script says: ') + removing)
    made_from = cached_tree()
    if made_from is None or not os.path.isdir(made_from) or not os.path.samefile(made_from, tree):
        failures.append('%s: the build directory names the source tree %s' % (step, made_from))
    started = subprocess.run([program, '-n', '-c', 'zzzzzz'], stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT)
    if started.returncode != 0 or b'zzzzzz' not in started.stdout:
        failures.append(step + ': the program does not start')


run('a root made anew', False)
if failures:
    sys.exit(failures[0])

name_tree(os.path.join(folder, 'moved', 'program'))
run('after a tree that was moved', True)
before = written()
run('the same tree again', False)
if before is None or written() != before:
    failures.append('the same tree again: the program in the build directory was written again')

second = os.path.join(folder, 'second', 'program')
os.makedirs(second)
name_tree(second)
run('after a second tree', True)

for failure in failures:
    print(failure)
sys.exit(1 if failures else 0)
