#!/usr/bin/env python3
# root_moved_check.py <build_and_install.py> <folder> <toolchain dir> <toolchain name> <basespec> <data> <jobs>
#                     <option of the script>... -- <option of a bake>...
# Checks that a root can be moved. The script builds the program into <folder>/first/root, which is made
# anew with the toolchain linked into it (toolchain_link.py), fills it from <folder>/origin, a copy of
# <data> with the basespec in its folder basespecs, and bakes the basespec there. Then <folder>/first is renamed to
# <folder>/second, so the place the root was made in is gone: a run that read it would fail, and one that
# wrote it would make it again. In the root where it now lies:
#   - no file names the first place, the build directories of the program and of the base set aside,
#     and no link leads there
#   - the program starts on its base
#   - the program's --test runs the root's tests, and every one passes
#   - --bake=<base> -r stops, since CMake's cache keeps the place a build directory was made in, and
#     leaves newest and the slot as they were
#   - --bake=<base> alone bakes from nothing into the other slot, the program starts on that slot, and
#     the base's build directory names the first place no longer
#   - the script builds the program again: it says that the program was built in another place and
#     removes its build directory, after which no file of the root names the first place
# and the first place is still gone when all of it is done.

import os
import shutil
import subprocess
import sys

import slots

script, folder, toolchain, toolchain_name, given_basespec, data, jobs = sys.argv[1:8]
split = sys.argv.index('--', 8)
script_options, bake_options = sys.argv[8:split], sys.argv[split + 1:]
here = os.path.dirname(os.path.realpath(__file__))
name = os.path.basename(given_basespec)
first, second = os.path.join(folder, 'first'), os.path.join(folder, 'second')
failures = []


def said_by(command):
    done = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    said = done.stdout.decode('latin-1')
    sys.stderr.write(said)
    return done.returncode, said


# the files under a root that name the first place, and the links that lead there
def naming_first(root, set_aside):
    found = []
    for at, folders, names in os.walk(root):
        folders[:] = [f for f in folders if os.path.relpath(os.path.join(at, f), root) not in set_aside]
        for entry in folders + names:
            path = os.path.join(at, entry)
            if os.path.islink(path):
                if os.path.join(os.path.dirname(path), os.readlink(path)).startswith(first):
                    found.append(os.path.relpath(path, root))
            elif os.path.isfile(path):
                with open(path, 'rb') as f:
                    if first.encode() in f.read():
                        found.append(os.path.relpath(path, root))
    return sorted(found)


def expect_none_naming(step, root, set_aside):
    found = naming_first(root, set_aside)
    if found:
        failures.append('%s: %d files or links name the place the root was made in, the first %s'
                        % (step, len(found), found[0]))


def expect_start(step, root, slot):
    library = os.path.join(root, 'bases', name, slot, 'lib', 'matchmaker', 'libmatchmaker.so')
    status, said = said_by([os.path.join(root, 'bin', 'matchmaker'), '-l', library, '-n', '-c', ':len'])
    if status != 0 or 'letter terms begin at index' not in said:
        failures.append('%s: the program does not start on the base in slot %s' % (step, slot))


shutil.rmtree(folder, ignore_errors=True)
root = os.path.join(first, 'root')
subprocess.run([sys.executable, os.path.join(here, 'toolchain_link.py'), toolchain, toolchain_name, root],
               check=True)
origin = os.path.join(folder, 'origin')
shutil.copytree(data, origin)
os.makedirs(os.path.join(origin, 'basespecs'), exist_ok=True)
shutil.copy(given_basespec, os.path.join(origin, 'basespecs', name))
status, said = said_by([sys.executable, script, '--root=' + root, '--bake=' + name, '--fill=' + origin,
                        '-j', jobs] + script_options + bake_options)
if status != 0:
    sys.exit('the build in the first place ended with the exit status %d' % status)
expect_start('in the first place', root, 'A')
if failures:
    sys.exit(failures[0])

os.rename(first, second)
root = os.path.join(second, 'root')
base = os.path.join(root, 'bases', name)
program = [os.path.join(root, 'bin', 'matchmaker'), '--bake=' + name, '--jobs=' + jobs] + bake_options
builds = {'build', os.path.join('bases', name, 'build')}
expect_none_naming('moved', root, builds)
expect_start('moved', root, 'A')
status, said = said_by([os.path.join(root, 'bin', 'matchmaker'), '--test', '-j', jobs])
if status != 0:
    failures.append('moved: the root\'s tests ended with the exit status %d' % status)

before = slots.state(base, 'A')
status, said = said_by(program + ['-r'])
if status == 0:
    failures.append('-r in the moved root: the bake ended with the exit status 0')
if slots.newest(base) != 'A':
    failures.append('-r in the moved root: newest names %s' % slots.newest(base))
failures += slots.changes('-r in the moved root', base, 'A', before)

status, said = said_by(program)
if status != 0:
    failures.append('from nothing in the moved root: the bake ended with the exit status %d' % status)
elif slots.newest(base) != 'B':
    failures.append('from nothing in the moved root: newest names %s' % slots.newest(base))
else:
    expect_start('from nothing in the moved root', root, 'B')
failures += slots.changes('from nothing in the moved root', base, 'A', before)
expect_none_naming('from nothing in the moved root', root, {'build'})

removing = 'the program was built in another place: removing ' + os.path.join(root, 'build')
status, said = said_by([sys.executable, script, '--root=' + root, '-j', jobs] + script_options)
if status != 0:
    failures.append('the script in the moved root ended with the exit status %d' % status)
if removing not in said.splitlines():
    failures.append('the script in the moved root does not say: ' + removing)
expect_start('the script in the moved root', root, slots.newest(base) or 'A')
expect_none_naming('the script in the moved root', root, set())

if os.path.lexists(first):
    failures.append('the place the root was made in is there again: ' + first)
for failure in failures:
    print(failure)
sys.exit(1 if failures else 0)
