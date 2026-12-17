#!/usr/bin/env python3
# mini_api_check.py <matchmaker.h> <libmatchmaker.so>
# Checks that the functions an installed matchmaker.h declares are the functions the library beside it
# exports, and prints their names in order for expect_output.py to compare, so a function joins or leaves
# the interface only with its line in the expected file.

import re
import shutil
import subprocess
import sys

header, library = sys.argv[1:3]
with open(header) as f:
    code = re.sub(r'/\*.*?\*/|//[^\n]*', '', f.read(), flags=re.DOTALL)
declared = set(re.findall(r'\b(mm_\w+)\s*\(', code))

nm = shutil.which('nm') or shutil.which('llvm-nm')
symbols = subprocess.run([nm, '-D', '--defined-only', library], stdout=subprocess.PIPE, check=True)
exported = set(re.findall(r'^\S+ T (mm_\w+)$', symbols.stdout.decode('latin-1'), re.MULTILINE))

for name in sorted(declared - exported):
    sys.stderr.write('declared and not exported: %s\n' % name)
for name in sorted(exported - declared):
    sys.stderr.write('exported and not declared: %s\n' % name)
for name in sorted(declared | exported):
    print(name)
sys.exit(0 if declared == exported else 1)
