#!/usr/bin/env python3
# engine_source_check.py <driver_check> <repository> <work dir> <scenario>
# Checks the engine's source the driver carries, and how the driver writes it into a folder:
#   whole     the folder holds a file for each name the driver lists and nothing else, each with the
#             bytes of the repository's file of that name; a file of each of the engine's parts, of
#             matchable's tests and the two licenses are among them, and no data, no test of the
#             library and nothing of the program
#   again     a second write touches no file and no folder
#   changed   one written file gets other bytes of the same count: a write writes that file anew and
#             touches no other
#   refuses   no written file can be written to
#   removed   what the driver doesn't carry is gone after a write: a file, a folder, a link, and what
#             lies where a carried file or folder belongs; a link there is removed and never written
#             through
# Each scenario ends with the folder checked as in whole. refuses needs a user who isn't root: without
# one the check ends with 77.

import os
import shutil
import stat
import subprocess
import sys

driver_check, repository, work, scenario = sys.argv[1:5]
source = os.path.join(work, 'source')

PARTS = ['LICENSE', 'matchable/LICENSE', 'matchable/CMakeLists.txt',
         'matchable/include/matchable/matchable.h', 'matchable/src/MatchableMaker.cpp',
         'matchable/test/programs/test_ok.cpp', 'matchable/test/programs/multi_tu/main.cpp',
         'matchable/test/include/test_ok.h', 'matchable/test_scripts/run_all.sh',
         'matchmaker/include/matchmaker/matchmaker.h',
         'matchmaker/src/matchmaker.cpp', 'matchmaker/templates/leaf.cpp',
         'matchmaker/scripts/generate_code.py', 'matchmaker/workspace_common/CMakeLists.txt',
         'matchmaker/data_reader/CMakeLists.txt', 'matchmaker/data_reader/src/data_reader.cpp',
         'matchmaker/data_reader/importers/src/dataset.cpp']
LEFT_OUT = ['matchmaker/test/', 'matchmaker/data_reader/data/', 'program/', 'scripts/']


def fail(what):
    print('problem: ' + what)
    sys.exit(1)


def write():
    done = subprocess.run([driver_check, 'write', source], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if done.returncode != 0:
        fail('driver_check write ended with ' + str(done.returncode) + ': ' + done.stdout.decode())


def listed():
    done = subprocess.run([driver_check, 'list'], stdout=subprocess.PIPE)
    if done.returncode != 0:
        fail('driver_check list ended with ' + str(done.returncode))
    return done.stdout.decode().splitlines()


def held(path):
    with open(path, 'rb') as file:
        return file.read()


# every file and folder under the written source, by its path from there
def found():
    files, folders = [], []
    for folder, names, file_names in os.walk(source):
        relative = os.path.relpath(folder, source)
        folders += [os.path.normpath(os.path.join(relative, name)) for name in names]
        files += [os.path.normpath(os.path.join(relative, name)) for name in file_names]
    return sorted(files), sorted(folders)


def stamps():
    files, folders = found()
    return {path: os.lstat(os.path.join(source, path)) for path in files + folders}


def same(before, after):
    return (before.st_ino, before.st_mtime_ns, before.st_mode) == \
           (after.st_ino, after.st_mtime_ns, after.st_mode)


# the folders the names lie in, each with the folders above it
def folders_of(names):
    folders = set()
    for name in names:
        while os.path.dirname(name):
            name = os.path.dirname(name)
            folders.add(name)
    return sorted(folders)


def check_whole(names):
    files, folders = found()
    if files != sorted(names) or folders != folders_of(names):
        fail('the folder holds other files or folders than the driver lists: ' +
             ', '.join(sorted(set(files + folders) ^ set(names + folders_of(names)))[:5]))
    for path in files + folders:
        if os.path.islink(os.path.join(source, path)):
            fail(path + ' is a link')
    for name in names:
        if held(os.path.join(source, name)) != held(os.path.join(repository, name)):
            fail(name + ' differs from the repository\'s file')


def whole(names):
    for part in PARTS:
        if part not in names:
            fail('the driver doesn\'t carry ' + part)
    for name in names:
        if any(name.startswith(left) for left in LEFT_OUT) or os.path.basename(name).startswith('.'):
            fail('the driver carries ' + name)
    if len(set(names)) != len(names):
        fail('the driver lists a name twice')


def again(names):
    before = stamps()
    write()
    after = stamps()
    touched = [path for path in before if path not in after or not same(before[path], after[path])]
    if touched or len(after) != len(before):
        fail('a second write touched ' + ', '.join(touched[:5]))


def changed(names):
    name = next(name for name in names if os.path.getsize(os.path.join(source, name)) > 0)
    path = os.path.join(source, name)
    bytes_before = held(path)
    os.chmod(path, stat.S_IRUSR | stat.S_IWUSR)
    with open(path, 'r+b') as file:
        file.write(bytes([bytes_before[0] ^ 1]))
    before = stamps()
    write()
    after = stamps()
    if same(before[name], after[name]):
        fail(name + ' was changed and is not written anew')
    if after[name].st_mode & 0o222:
        fail(name + ' was written anew and can be written to')
    folders = set(found()[1])
    touched = [path for path in before
               if path != name and path not in folders and not same(before[path], after[path])]
    if touched:
        fail('a write for ' + name + ' alone touched ' + ', '.join(touched[:5]))


def refuses(names):
    if os.geteuid() == 0:
        sys.exit(77)
    for name in names:
        path = os.path.join(source, name)
        if os.lstat(path).st_mode & 0o222:
            fail(name + ' has a write permission')
        try:
            with open(path, 'ab'):
                pass
            fail(name + ' opens for writing')
        except PermissionError:
            pass


# three of the source's folders that hold files alone get, in turn: a stranger, a folder where a file
# belongs and a link where another belongs, to a file of the same bytes; a file where the folder belongs;
# a link out of the folder where the folder belongs
def removed(names):
    folders = folders_of(names)
    leaves = [folder for folder in folders if not any(other.startswith(folder + '/') for other in folders)]
    crowded, replaced, linked = leaves[:3]
    in_the_way, link_in_the_way = [name for name in names if os.path.dirname(name) == crowded][:2]
    for stranger in ['stranger', os.path.join(crowded, 'stranger.cpp'),
                     os.path.join('strangers', 'deep', 'stranger.h')]:
        os.makedirs(os.path.dirname(os.path.join(source, stranger)), exist_ok=True)
        with open(os.path.join(source, stranger), 'w') as file:
            file.write('not carried\n')
    os.makedirs(os.path.join(source, 'strangers', 'empty'))
    os.remove(os.path.join(source, in_the_way))
    os.makedirs(os.path.join(source, in_the_way, 'inside'))
    shutil.rmtree(os.path.join(source, replaced))
    with open(os.path.join(source, replaced), 'w') as file:
        file.write('a file where a folder belongs\n')

    outside = os.path.join(work, 'outside')
    kept = os.path.join(outside, 'kept')
    os.makedirs(outside)
    with open(kept, 'w') as file:
        file.write('outside the folder\n')
    same_bytes = os.path.join(outside, 'same_bytes')
    shutil.copyfile(os.path.join(source, link_in_the_way), same_bytes)
    os.symlink(kept, os.path.join(source, 'link'))
    os.symlink(outside, os.path.join(source, 'linked_folder'))
    os.remove(os.path.join(source, link_in_the_way))
    os.symlink(same_bytes, os.path.join(source, link_in_the_way))
    shutil.rmtree(os.path.join(source, linked))
    os.symlink(outside, os.path.join(source, linked))

    write()
    if sorted(os.listdir(outside)) != ['kept', 'same_bytes'] or held(kept) != b'outside the folder\n':
        fail('a write went through a link and out of the folder')


shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
names = listed()
if not names:
    fail('the driver carries no file')
write()
check_whole(names)
scenarios = {'whole': whole, 'again': again, 'changed': changed, 'refuses': refuses, 'removed': removed}
scenarios[scenario](names)
check_whole(names)
