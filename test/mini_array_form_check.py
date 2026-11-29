#!/usr/bin/env python3
# mini_array_form_check.py <build dir> <library dir> <binary | text>
# Checks the form of a mini build's generated arrays (workspace/generated_src/arrays): the stage 1 reader
# recorded the form it wrote them in, and the install records the same. In the binary form every file of
# ints is <name>.bin, which <name>.cpp alone includes, a whole array's <name>.inc holds its count, and
# libmatchmaker.so holds the symbol mm_arrays_<name> for each binary file and no other. In the text form
# no file is binary, no source includes one, and the library holds no mm_arrays_ symbol.

import os
import re
import shutil
import subprocess
import sys

build, lib_dir, form = sys.argv[1].rstrip('/'), sys.argv[2], sys.argv[3]
arrays = os.path.join(build, 'workspace', 'generated_src', 'arrays')
failures = []


def read(path):
    if not os.path.exists(path):
        failures.append('no ' + path)
        return ''
    with open(path) as f:
        return f.read()


if read(os.path.join(arrays, 'form')) != form + '\n':
    failures.append('the stage 1 reader did not record the %s form' % form)
config = os.path.join(lib_dir, 'cmake', 'matchmaker-config.cmake')
if 'set(matchmaker_ARRAY_FORM %s)' % form not in read(config):
    failures.append('%s does not record the %s form' % (config, form))

names = os.listdir(arrays)
binaries = sorted(n[:-4] for n in names if n.endswith('.bin'))
sources = sorted(n[:-4] for n in names if n.endswith('.cpp'))
nm = shutil.which('nm') or shutil.which('llvm-nm')
symbols = subprocess.run([nm, os.path.join(lib_dir, 'libmatchmaker.so')], stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT).stdout.decode('latin-1')
defined = sorted(re.findall(r'^\S+ \S mm_arrays_(\w+)$', symbols, re.MULTILINE))

def listed(names):
    return ' '.join(names[:5]) + (' and %d more' % (len(names) - 5) if len(names) > 5 else '')


if form == 'binary':
    if not binaries:
        failures.append('no binary files')
    if sorted(set(sources) - set(binaries)):
        failures.append('sources without a binary file: ' + listed(sorted(set(sources) - set(binaries))))
    if sorted(set(binaries) - set(sources)):
        failures.append('binary files without a source: ' + listed(sorted(set(binaries) - set(sources))))
    for name in sources:
        binary = os.path.join(os.path.abspath(arrays), name + '.bin')
        expected = '#include <incbin.h>\nMM_INCBIN(%s, "%s");\n' % (name, binary)
        if read(os.path.join(arrays, name + '.cpp')) != expected:
            failures.append('%s.cpp does not include %s.bin alone' % (name, name))
    for name in binaries:
        size = os.path.getsize(os.path.join(arrays, name + '.bin'))
        whole = os.path.join(arrays, name + '.inc')
        if size % 4 != 0:
            failures.append('%s.bin holds %d bytes' % (name, size))
        elif os.path.exists(whole) and read(whole) != '%d\n' % (size // 4):
            failures.append('%s.inc does not hold the count of %s.bin, %d' % (name, name, size // 4))
    if defined != binaries:
        failures.append('libmatchmaker.so defines mm_arrays_ for %d names, not the %d binary files: %s'
                        % (len(defined), len(binaries), listed(sorted(set(defined) ^ set(binaries)))))
else:
    if binaries:
        failures.append('binary files: ' + listed(binaries))
    for name in sources:
        if 'MM_INCBIN' in read(os.path.join(arrays, name + '.cpp')):
            failures.append(name + '.cpp includes a binary file')
    if defined:
        failures.append('libmatchmaker.so defines mm_arrays_ for ' + listed(defined))

for failure in failures[:20]:
    print(failure)
if len(failures) > 20:
    print('and %d more' % (len(failures) - 20))
print('%s form: %d binary files, %d sources, %d mm_arrays_ symbols'
      % (form, len(binaries), len(sources), len(defined)))
sys.exit(1 if failures else 0)
