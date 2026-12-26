#!/usr/bin/env python3
# mini_build_compiles_check.py <log> <build dir>
# Checks the log that build_and_install.py --time-compiles wrote during mini_build: every line well formed,
# compiles timed from matchable, its tests, the data reader and the workspace, and each source of the
# libraries, a leaf's or another of the workspace or one of matchmaker's src, compiled once. The engine's
# source is the one the program wrote into <build dir>/source.

import re
import sys

log, build = sys.argv[1:3]
build = build.rstrip('/')
with open(log) as f:
    lines = f.read().splitlines()

sources = []
failures = []
for line in lines:
    m = re.fullmatch(r'\d+\.\d\d (\d+) (.+)', line)
    if m is None or int(m.group(1)) <= 0:
        failures.append('malformed line: ' + line)
    else:
        sources.append(m.group(2))

src = build + '/source/matchmaker/src/'
expected = {
    'matchable': '/source/matchable/src/MatchableMaker.cpp',
    "matchable's tests": '/source/matchable/test/programs/',
    'the data reader': '/source/matchmaker/data_reader/src/',
    'the importers': '/source/matchmaker/data_reader/importers/src/',
    'workspace': build + '/workspace/',
    "matchmaker's src": src,
}
for part, fragment in expected.items():
    if not any(fragment in s for s in sources):
        failures.append('no compile timed from ' + part + ' (' + fragment + ')')

library = [s for s in sources if s.startswith(build + '/workspace/') or s.startswith(src)]
for source in sorted(set(library)):
    if library.count(source) != 1:
        failures.append('compiled %d times: %s' % (library.count(source), source))

with open(build + '/workspace/leaf_list', encoding='latin-1') as f:
    leaves = [line.split(' ')[0] for line in f.read().splitlines() if line]
if not leaves:
    failures.append('no leaves in the leaf list')
for leaf in leaves:
    if build + '/workspace/generated_src/' + leaf + '.cpp' not in sources:
        failures.append('leaf %s was not compiled' % leaf)

for failure in failures:
    print(failure)
print('%d compiles timed' % len(sources))
sys.exit(1 if failures else 0)
