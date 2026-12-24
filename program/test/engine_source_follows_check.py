#!/usr/bin/env python3
# engine_source_follows_check.py <cmake> <generator> <driver_check> <repository> <work dir>
# Checks that a build takes the engine's source in anew. A copy of the program and of every file
# <driver_check> lists is made under <work dir>, and built and installed there into a root of its own,
# without the terminal windows and the window. Then one carried file of the copy gets more bytes and the
# copy is built and installed again; then one carried file is removed, a new one joins a carried folder,
# and the copy is built and installed a third time. What the driver each build installed lists and writes
# has to be the copy as it is then (engine_source_check.py, whole).

import os
import shutil
import subprocess
import sys

cmake, generator, driver_check, repository, work = sys.argv[1:6]
tree = os.path.join(work, 'tree')
build = os.path.join(work, 'build')
root = os.path.join(work, 'root')
CHANGED = 'matchmaker/templates/leaf.cpp'
REMOVED = 'matchmaker/workspace_common/link_pool.cmake'
ADDED = 'matchmaker/src/added_by_the_check.h'


def fail(what):
    print('problem: ' + what)
    sys.exit(1)


def run(command):
    done = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if done.returncode != 0:
        fail(' '.join(command) + ' ended with ' + str(done.returncode) + ':\n' + done.stdout.decode())
    return done.stdout.decode()


def build_and_check():
    run([cmake, '--build', build])
    run([cmake, '--install', build])
    built = os.path.join(root, 'tests', 'tools', 'driver_check')
    check = os.path.join(os.path.dirname(os.path.realpath(__file__)), 'engine_source_check.py')
    run([sys.executable, check, built, tree, os.path.join(work, 'written'), 'whole'])
    return run([built, 'list']).splitlines()


shutil.rmtree(work, ignore_errors=True)
shutil.copytree(os.path.join(repository, 'program'), os.path.join(tree, 'program'),
                ignore=shutil.ignore_patterns('__pycache__'))
for name in run([driver_check, 'list']).splitlines():
    os.makedirs(os.path.dirname(os.path.join(tree, name)), exist_ok=True)
    shutil.copyfile(os.path.join(repository, name), os.path.join(tree, name))

run([cmake, '-S', os.path.join(tree, 'program'), '-B', build, '-G', generator, '-DCMAKE_BUILD_TYPE=Release',
     '-DCMAKE_INSTALL_PREFIX=' + root, '-Dncurses=OFF', '-Dfltk=OFF',
     '-DCMAKE_DISABLE_FIND_PACKAGE_Curses=ON', '-DCMAKE_DISABLE_FIND_PACKAGE_FLTK=ON'])

names = build_and_check()
for name in [CHANGED, REMOVED]:
    if name not in names:
        fail('the driver doesn\'t carry ' + name + ', which this check changes')

with open(os.path.join(tree, CHANGED), 'a') as file:
    file.write('// more bytes\n')
build_and_check()

os.remove(os.path.join(tree, REMOVED))
with open(os.path.join(tree, ADDED), 'w') as file:
    file.write('// a file that joined the folder\n')
names = build_and_check()
if ADDED not in names:
    fail('the build after ' + ADDED + ' joined its folder doesn\'t carry it')
if REMOVED in names:
    fail('the build after ' + REMOVED + ' was removed still carries it')
