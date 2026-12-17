#!/usr/bin/env python3
# extract_data_check.py <cmake> <extract_data.cmake> <work dir>
# Runs extract_data.cmake on made-up archives of one file each: a folder holds what its archives hold,
# also after an archive got another member in place of the first, a folder whose archives are as they
# were unpacked is left as it is, and each dataset written by hand is there as it is now.

import os
import shutil
import subprocess
import sys
import tarfile
import zipfile

cmake, script, work = sys.argv[1:4]
data, out = os.path.join(work, 'data'), os.path.join(work, 'out')
shutil.rmtree(work, ignore_errors=True)
failures = []


# the archive with one member; packed an hour ago unless it is a change, so it is older than its unpacking
def pack(archive, member, change=False):
    path = os.path.join(data, archive)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if archive.endswith('.zip'):
        with zipfile.ZipFile(path, 'w') as z:
            z.writestr(member, member + '\n')
    else:
        source = os.path.join(work, member)
        with open(source, 'w') as f:
            f.write(member + '\n')
        with tarfile.open(path, 'w:gz') as t:
            t.add(source, arcname=member)
    if not change:
        hour_ago = os.stat(path).st_mtime - 3600
        os.utime(path, (hour_ago, hour_ago))


def unpack():
    subprocess.run([cmake, '-DDATA=' + data, '-DOUT=' + out, '-P', script], check=True)


def expect(folder, files, what):
    found = sorted(n for n in os.listdir(os.path.join(out, folder)) if not n.startswith('.'))
    if found != sorted(files):
        failures.append('%s: %s holds %s, expected %s' % (what, folder, found, sorted(files)))


first = {'3201/3201.zip': 'a', '3201/files.zip': 'b', '3202/3202.zip': 'c', '3202/files.zip': 'd',
         '3203/3203.zip': 'e', '3203/files.zip': 'f', '51155/51155-0.zip': 'g',
         'Crumbs/Crumbs.tar.gz': 'keys'}
for archive, member in first.items():
    pack(archive, member)


def write_by_hand(name, text):
    with open(os.path.join(data, name), 'w') as f:
        f.write(text)


def expect_by_hand(name, text, what):
    with open(os.path.join(out, name)) as f:
        if f.read() != text:
            failures.append(what + ': the dataset ' + name + ' written by hand differs')


write_by_hand('shtroizel', 'first\n')
write_by_hand('a-fork', 'fork\n')
unpack()
expect_by_hand('shtroizel', 'first\n', 'the first unpacking')
expect_by_hand('a-fork', 'fork\n', 'the first unpacking')
for folder in ('3201', '3202', '3203', '51155', 'Crumbs'):
    expect(folder, [m for a, m in first.items() if a.startswith(folder + '/')], 'the first unpacking')

with open(os.path.join(out, '3202', 'added'), 'w') as f:
    f.write('a file the unpacking is to leave\n')
pack('Crumbs/Crumbs.tar.gz', 'hints', change=True)
pack('3201/files.zip', 'b2', change=True)
write_by_hand('shtroizel', 'second\n')
unpack()
expect_by_hand('shtroizel', 'second\n', 'a changed file')
expect_by_hand('a-fork', 'fork\n', 'an unchanged file')
expect('Crumbs', ['hints'], 'an archive with another member')
expect('3201', ['a', 'b2'], 'one changed archive of two')
expect('3202', ['c', 'd', 'added'], 'archives as they were')

for failure in failures:
    print(failure)
sys.exit(1 if failures else 0)
