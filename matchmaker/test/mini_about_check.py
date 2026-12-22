#!/usr/bin/env python3
# mini_about_check.py <base's folder> <repository> <toolchain's name | system>
# Checks the file about of a base's newest slot (slots.py), which a bake writes as matchable text. It has
# to hold the list the base's build directory keeps, each entry in its order with its marks, and for
# each entry that is a dataset the SHA-256 of the dataset as the build's workspace holds it; an entry
# that is a book has none. Its attributes, in this order, are the list's own, then engine_version, the
# version of the engine in <repository>, engine_commit, the commit <repository> is at, with a + after it
# when the tree held changes, and left out for a tree that is no clone, then toolchain, the name of the
# toolchain that built the base or system, and baked, the time of the bake as UTC, which lies between the
# time the build directory was given its list and now.

import calendar
import hashlib
import os
import re
import subprocess
import sys
import time

import slots

base, repository, toolchain = sys.argv[1:4]
build = os.path.join(base, 'build')
failures = []


# a file of matchable text: its attributes in their order, the lines that declare its matchable, and
# its entries in their order, each a name with its values
def text(path):
    attributes, declared, entries = [], [], []
    with open(path) as f:
        for line in f.read().splitlines():
            if line.startswith('#') or not line.strip():
                continue
            if line.startswith('attribute '):
                attributes.append(tuple(line.split(' ', 2)[1:]))
            elif line.startswith('matchable ') or line.startswith('  '):
                declared.append(line)
            else:
                fields = re.split(r' {2,}', line)
                entries.append((fields[0], dict(field.split('=', 1) for field in fields[1:])))
    return attributes, declared, entries


def sha256(path):
    with open(path, 'rb') as f:
        return hashlib.sha256(f.read()).hexdigest()


slot = slots.newest(base)
about = os.path.join(base, str(slot), 'about')
if not os.path.isfile(about):
    print('no file ' + about)
    sys.exit(1)
kept = os.path.join(build, 'base')
listed_attributes, listed_declared, listed = text(kept)
attributes, declared, entries = text(about)

expected = []
for name, values in listed:
    dataset = os.path.join(build, 'workspace', 'datasets', name)
    if os.path.isfile(dataset):
        values = dict(values, sha256='"' + sha256(dataset) + '"')
    expected.append((name, values))
if not any('sha256' in values for _, values in expected):
    failures.append('no entry of ' + kept + ' is a dataset of the workspace, so the check finds nothing')
if [name for name, _ in entries] != [name for name, _ in expected]:
    failures.append('about lists %s, not %s' % (' '.join(name for name, _ in entries),
                                                ' '.join(name for name, _ in expected)))
else:
    for (name, values), (_, wanted) in zip(entries, expected):
        if values != wanted:
            failures.append('about has %s with %s, not %s' % (name, values, wanted))
if declared != listed_declared + ['  property std::string sha256']:
    failures.append('about declares its matchable as:\n' + '\n'.join(declared))

with open(os.path.join(repository, 'matchmaker', 'workspace_common', 'CMakeLists.txt')) as f:
    version = re.search(r'project\(matchmaker VERSION ([0-9.]+)\)', f.read()).group(1)
head = subprocess.run(['git', '-C', repository, 'rev-parse', 'HEAD'], stdout=subprocess.PIPE,
                      stderr=subprocess.DEVNULL)
commit = head.stdout.decode().strip() if head.returncode == 0 else None
names = [name for name, _ in listed_attributes] + ['engine_version']
names += (['engine_commit'] if commit else []) + ['toolchain', 'baked']
if [name for name, _ in attributes] != names:
    failures.append('the attributes of about are %s, not %s'
                    % (' '.join(name for name, _ in attributes), ' '.join(names)))
else:
    given = dict(attributes)
    for name, value in listed_attributes:
        if given[name] != value:
            failures.append('about has %s %s, and the list %s' % (name, given[name], value))
    if given['engine_version'] != version:
        failures.append('engine_version is %s, not %s' % (given['engine_version'], version))
    if commit and given['engine_commit'] not in (commit, commit + '+'):
        failures.append('engine_commit is %s, and the tree is at %s' % (given['engine_commit'], commit))
    if given['toolchain'] != toolchain:
        failures.append('toolchain is %s, not %s' % (given['toolchain'], toolchain))
    try:
        baked = calendar.timegm(time.strptime(given['baked'], '%Y-%m-%dT%H:%M:%SZ'))
    except ValueError:
        failures.append('baked is no time as 2026-12-21T18:03:11Z: ' + given['baked'])
    else:
        if not int(os.stat(kept).st_mtime) <= baked <= time.time():
            failures.append('baked, %s, lies before the build was given its list or after now'
                            % given['baked'])

for failure in failures:
    print(failure)
print('%s: %d entries, %d problems' % (about, len(entries), len(failures)))
sys.exit(1 if failures else 0)
