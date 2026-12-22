#!/usr/bin/env python3
# version_check.py <repository>
# Checks the version against the changelog's rule. The program and the library name one version, in the
# project() line of program/CMakeLists.txt and of matchmaker/workspace_common/CMakeLists.txt. The
# changelog's first release is the last one made. While its part [Unreleased] lists an entry under
# Removed, the version's first two numbers have to be above that release's, since a removed command,
# option or function raises the second number; without such an entry the version is the release's or
# above it.

import os
import re
import sys

repository = sys.argv[1]
failures = []


def project_version(path):
    with open(os.path.join(repository, path)) as f:
        found = re.search(r'^project\(matchmaker VERSION (\d+)\.(\d+)\.(\d+)\)', f.read(), re.M)
    if found is None:
        failures.append(path + ' has no line project(matchmaker VERSION <n>.<n>.<n>)')
        return None
    return tuple(int(n) for n in found.groups())


def said(version):
    return '.'.join(str(n) for n in version)


program = project_version('program/CMakeLists.txt')
library = project_version('matchmaker/workspace_common/CMakeLists.txt')
if program and library and program != library:
    failures.append('the program is %s and the library %s' % (said(program), said(library)))

with open(os.path.join(repository, 'CHANGELOG.md')) as f:
    changelog = f.read()
releases = re.findall(r'^## \[(\d+)\.(\d+)\.(\d+)\]', changelog, re.M)
unreleased = re.search(r'^## \[Unreleased\]\n(.*?)(?=^## \[)', changelog, re.M | re.S)
removed = unreleased and re.search(r'^### Removed\n+- ', unreleased.group(1), re.M)
if not releases:
    failures.append('CHANGELOG.md names no release')
elif program:
    release = tuple(int(n) for n in releases[0])
    if removed and program[:2] <= release[:2]:
        failures.append('CHANGELOG.md lists what is removed since %s, and the version is %s: a removed '
                        'command, option or function raises the second number'
                        % (said(release), said(program)))
    elif program < release:
        failures.append('the version is %s, below the release %s of CHANGELOG.md'
                        % (said(program), said(release)))

for failure in failures:
    print(failure)
sys.exit(1 if failures else 0)
