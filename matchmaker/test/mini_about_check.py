#!/usr/bin/env python3
# mini_about_check.py <base's folder> <repository> <toolchain's name | system> [<setting>=<value>]...
# Checks the file about of a base's newest slot (slots.py), which a bake writes as matchable text. It has
# to hold the basespec the base's build directory keeps, each entry in its order with its marks, and for
# each entry that is a dataset the SHA-256 of the dataset as the build's workspace holds it; an entry
# that is a book has none. Its attributes, in this order, are the basespec's own, then engine_version, the
# version of the engine in <repository>, engine_commit, the commit <repository> is at, with a + after it
# when the tree held changes, and left out for a tree that is no clone, then toolchain, the name of the
# toolchain that built the base or system, then compiler and compiler_version, the kind and the version
# of the compiler the build directory's cmake files name, as that compiler says them, then the bake's
# settings, debug, export, leaf_budget, array_budget and array_form, and baked, the time of the bake as
# UTC, which lies between the time the build directory was given its basespec and now. Each setting given
# has to have the value given: the budgets are the ones the data was read with, which a bake that goes
# on with -r and names others leaves as they are.

import calendar
import glob
import hashlib
import os
import re
import subprocess
import sys
import time

import slots

base, repository, toolchain = sys.argv[1:4]
settings = dict(setting.split('=', 1) for setting in sys.argv[4:])
SETTINGS = ['debug', 'export', 'leaf_budget', 'array_budget', 'array_form']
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


# the kind and the version of the compiler a build directory's cmake files name, as cmake calls them,
# read from what the compiler says of itself
def compiler_of(build):
    found = sorted(glob.glob(os.path.join(build, 'CMakeFiles', '*', 'CMakeCXXCompiler.cmake')),
                   key=os.path.getmtime)
    with open(found[-1]) as f:
        path = re.search(r'^set\(CMAKE_CXX_COMPILER "(.+)"\)$', f.read(), re.M).group(1)
    says = subprocess.run([path, '--version'], stdout=subprocess.PIPE).stdout.decode().splitlines()[0]
    clang = re.search(r'clang version (\d+(?:\.\d+)+)', says)
    if clang:
        return 'Clang', clang.group(1)
    return 'GNU', re.findall(r'\d+(?:\.\d+)+', says)[-1]


slot = slots.newest(base)
about = os.path.join(base, str(slot), 'about')
if not os.path.isfile(about):
    print('no file ' + about)
    sys.exit(1)
kept = os.path.join(build, 'basespec')
kept_attributes, kept_declared, kept_entries = text(kept)
attributes, declared, entries = text(about)

expected = []
for name, values in kept_entries:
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
if declared != kept_declared + ['  property std::string sha256']:
    failures.append('about declares its matchable as:\n' + '\n'.join(declared))

with open(os.path.join(repository, 'matchmaker', 'workspace_common', 'CMakeLists.txt')) as f:
    version = re.search(r'project\(matchmaker VERSION ([0-9.]+)\)', f.read()).group(1)
head = subprocess.run(['git', '-C', repository, 'rev-parse', 'HEAD'], stdout=subprocess.PIPE,
                      stderr=subprocess.DEVNULL)
commit = head.stdout.decode().strip() if head.returncode == 0 else None
names = [name for name, _ in kept_attributes] + ['engine_version']
names += (['engine_commit'] if commit else []) + ['toolchain', 'compiler', 'compiler_version']
names += SETTINGS + ['baked']
if [name for name, _ in attributes] != names:
    failures.append('the attributes of about are %s, not %s'
                    % (' '.join(name for name, _ in attributes), ' '.join(names)))
else:
    given = dict(attributes)
    for name, value in kept_attributes:
        if given[name] != value:
            failures.append('about has %s %s, and the basespec %s' % (name, given[name], value))
    if given['engine_version'] != version:
        failures.append('engine_version is %s, not %s' % (given['engine_version'], version))
    if commit and given['engine_commit'] not in (commit, commit + '+'):
        failures.append('engine_commit is %s, and the tree is at %s' % (given['engine_commit'], commit))
    if given['toolchain'] != toolchain:
        failures.append('toolchain is %s, not %s' % (given['toolchain'], toolchain))
    compiler = compiler_of(build)
    if (given['compiler'], given['compiler_version']) != compiler:
        failures.append('compiler and compiler_version are %s %s, and the build\'s compiler is %s %s'
                        % ((given['compiler'], given['compiler_version']) + compiler))
    for name in SETTINGS:
        if name in settings and given[name] != settings[name]:
            failures.append('%s is %s, not %s' % (name, given[name], settings[name]))
    if not given['leaf_budget'].isdigit() or not given['array_budget'].isdigit():
        failures.append('a budget is no whole number: leaf_budget %s, array_budget %s'
                        % (given['leaf_budget'], given['array_budget']))
    try:
        baked = calendar.timegm(time.strptime(given['baked'], '%Y-%m-%dT%H:%M:%SZ'))
    except ValueError:
        failures.append('baked is no time as 2026-12-21T18:03:11Z: ' + given['baked'])
    else:
        if not int(os.stat(kept).st_mtime) <= baked <= time.time():
            failures.append('baked, %s, lies before the build was given its basespec or after now'
                            % given['baked'])

for failure in failures:
    print(failure)
print('%s: %d entries, %d problems' % (about, len(entries), len(failures)))
sys.exit(1 if failures else 0)
