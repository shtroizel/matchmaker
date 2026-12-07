#!/usr/bin/env python3
# expect_terms.py <library dump> <command>...
# Runs the command and compares its standard output, "<count> terms" and a "[<term>]" line per term, with
# the terms of a dump mini_library_check printed (test/fixtures/reader0/expected/mini_library): the dump's
# count and its terms in the library's order, without what the dump says about each term.

import difflib
import subprocess
import sys

dump_path = sys.argv[1]
result = subprocess.run(sys.argv[2:], stdout=subprocess.PIPE)
if result.returncode != 0:
    sys.exit(sys.argv[2] + ' exited with ' + str(result.returncode))
actual = result.stdout.decode('latin-1')

with open(dump_path, encoding='latin-1', newline='') as f:
    dump = f.read().split('\n')
count = int(dump[0].split(' ')[0])
expected = dump[0] + '\n'
for line in dump[1:count + 1]:
    # a term line is "[<term>] pos=<parts of speech> os=<ordinal summation>" and what else the term has
    expected += line[:line.rindex('] pos=') + 1] + '\n'

if actual != expected:
    sys.stdout.writelines(difflib.unified_diff(expected.splitlines(True), actual.splitlines(True),
                                               dump_path + ' (terms)', 'actual'))
    sys.exit(1)
