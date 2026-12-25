#!/usr/bin/env python3

'''
Checks that the tests ctest reads in a folder start installed files alone: none names a file of the build
folder.

usage: start_installed_check.py root <tests>
       start_installed_check.py tree <build folder>
       start_installed_check.py catches <mutant>

root: the tests are a root's, <tests>/CTestTestfile.cmake. Each has to start through that root's
tools/run_test.sh, as a test that reads, writes or loads, under its own name, and no argument may name
the build folder, which the environment gives as build_folder.
tree: the tests are the build folder's own, the ones that need the source tree. An argument may name the
build folder as <build folder>/tree_tests alone, where those tests work.
catches: writes a root's or a build folder's CTestTestfile.cmake in the folder it is started in, with tests
that break a rule or none, and holds the check to what it then says.

Prints each problem, then the number of problems.
'''

import json
import os
import shutil
import subprocess
import sys

NAME_CHARACTERS = set('abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.+~')
PATH_CHARACTERS = NAME_CHARACTERS | {'/'}
TREE_TESTS = '/tree_tests'


def tests_of(folder):
    asked = subprocess.run(['ctest', '--show-only=json-v1'], cwd=folder, stdout=subprocess.PIPE)
    if asked.returncode != 0:
        sys.exit('ctest did not name the tests in ' + folder)
    return json.loads(asked.stdout)['tests']


# each place the text names the folder or something in it, as the path from the folder: / for the folder
# itself
def named(text, folder):
    found = []
    for spelling in {os.path.abspath(folder), os.path.realpath(folder)}:
        at = text.find(spelling)
        while at != -1:
            end = at + len(spelling)
            stop = end
            while stop < len(text) and text[stop] in PATH_CHARACTERS:
                stop += 1
            rest = text[end:stop]
            if (at == 0 or text[at - 1] not in NAME_CHARACTERS) and (not rest or rest[0] == '/'):
                found.append(os.path.normpath(rest or '/'))
            at = text.find(spelling, at + 1)
    return found


def check_root(tests):
    problems = []
    wrapper = os.path.join(tests, 'tools', 'run_test.sh')
    build = os.environ.get('build_folder', '')
    if not build:
        return ['the environment gives no build_folder']
    for test in tests_of(tests):
        name = test['name']
        command = test.get('command', [])
        if not command or os.path.realpath(command[0]) != os.path.realpath(wrapper):
            problems.append('{} starts {}: a test of a root starts through {}'.format(
                name, command[0] if command else 'nothing', wrapper))
            continue
        if len(command) < 3 or command[1] not in ('reads', 'writes', 'loads'):
            problems.append('{} is started as none of reads, writes and loads'.format(name))
        elif command[2] != name:
            problems.append('{} is started under the name {}: its log and its root would be that test\'s'
                            .format(name, command[2]))
        for argument in command[1:]:
            if named(argument, build):
                problems.append('{} names the build folder: {}'.format(name, argument))
    return problems


def check_tree(build):
    problems = []
    for test in tests_of(build):
        for argument in test.get('command', []):
            if any(path != TREE_TESTS and not path.startswith(TREE_TESTS + '/')
                   for path in named(argument, build)):
                problems.append('{} names the build folder outside {}: {}'.format(
                    test['name'], build + TREE_TESTS, argument))
    return problems


# a mutant: whose tests it holds, a root's or the tree's, the tests, and what the check has to say of each
# test that breaks a rule. In a test, {w} is the root's wrapper, {b} the build folder, {t} the root's tests
# and {o} another root's wrapper
MUTANTS = {
    'nothing': ('root', [
        'reads_it {w} reads reads_it bin/matchmaker -h',
        'writes_it {w} writes writes_it /bin/sh -c "bin/matchmaker -s < /dev/null"',
        'loads_it {w} loads loads_it /elsewhere/bases/all bin/matchmaker -l all -n -c :len',
        'beside {w} reads beside {b}ings/matchmaker {b}.kept/matchmaker /elsewhere{b}/matchmaker',
    ], []),
    'compiled_program': ('root', [
        'reads_it {w} reads reads_it bin/matchmaker -h',
        'handed {w} reads handed {b}/matchmaker -h',
    ], ['handed names the build folder: {b}/matchmaker']),
    'compiled_tool_in_a_command': ('root', [
        'sends_keys {w} writes sends_keys /bin/sh -c "bin/matchmaker & \'{b}/x_keys\' close"',
    ], ['sends_keys names the build folder: bin/matchmaker & \'{b}/x_keys\' close']),
    'folder_itself': ('root', [
        'looks {w} reads looks /bin/ls {b}',
    ], ['looks names the build folder: {b}']),
    'no_wrapper': ('root', [
        'direct /bin/sh -c "bin/matchmaker -h"',
    ], ['direct starts /bin/sh: a test of a root starts through {w}']),
    'another_wrapper': ('root', [
        'borrowed {o} reads borrowed bin/matchmaker -h',
    ], ['borrowed starts {o}: a test of a root starts through {w}']),
    'another_name': ('root', [
        'mine {w} writes yours bin/matchmaker -s',
    ], ['mine is started under the name yours: its log and its root would be that test\'s']),
    'no_kind': ('root', [
        'kindless {w} runs kindless bin/matchmaker -h',
    ], ['kindless is started as none of reads, writes and loads']),
    'tree_nothing': ('tree', [
        'builds /bin/sh -c "cmake -B \'{b}/tree_tests/one\' && \'{b}/tree_tests/one/root/bin/matchmaker\'"',
        'installed_tool {w} list {b}/tree_tests',
        'beside /bin/ls {b}ings/matchmaker',
    ], []),
    'tree_compiled_program': ('tree', [
        'builds /bin/ls {b}/tree_tests/one',
        'handed {b}/matchmaker -h',
    ], ['handed names the build folder outside {b}/tree_tests: {b}/matchmaker']),
    'tree_compiled_tool_in_a_command': ('tree', [
        'carried /bin/sh -c "\'{b}/driver_check\' list > \'{b}/tree_tests/carried\'"',
    ], ['carried names the build folder outside {b}/tree_tests: '
        '\'{b}/driver_check\' list > \'{b}/tree_tests/carried\'']),
    'tree_other_folder': ('tree', [
        'works_beside /bin/ls {b}/tree_tests_too/one',
    ], ['works_beside names the build folder outside {b}/tree_tests: {b}/tree_tests_too/one']),
    'tree_up_and_out': ('tree', [
        'climbs /bin/sh -c "{b}/tree_tests/../matchmaker -h"',
    ], ['climbs names the build folder outside {b}/tree_tests: {b}/tree_tests/../matchmaker -h']),
}


def check_catches(mutant):
    kind, tests, expected = MUTANTS[mutant]
    here = os.getcwd()
    places = {'b': os.path.join(here, 'build'), 't': os.path.join(here, 'tests')}
    places['w'] = os.path.join(places['t'], 'tools', 'run_test.sh')
    places['o'] = os.path.join(here, 'other', 'tests', 'tools', 'run_test.sh')
    for program in (places['w'], places['o'], os.path.join(places['b'], 'matchmaker')):
        os.makedirs(os.path.dirname(program))
        shutil.copy2(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'run_test.sh'), program)
    folder = places['t'] if kind == 'root' else places['b']
    with open(os.path.join(folder, 'CTestTestfile.cmake'), 'w') as f:
        for test in tests:
            f.write('add_test(' + test.format(**places) + ')\n')

    checked = subprocess.run([sys.executable, os.path.abspath(__file__), kind, folder],
                             env=dict(os.environ, build_folder=places['b']), stdout=subprocess.PIPE)
    said = checked.stdout.decode(errors='replace')
    print(said, end='')
    wanted = [line.format(**places) for line in expected] + ['{} problems'.format(len(expected))]
    problems = []
    if said.splitlines() != wanted:
        problems.append('the check said other than: ' + ' | '.join(wanted))
    if (checked.returncode == 0) != (not expected):
        problems.append('the check ended with {}'.format(checked.returncode))
    return problems


CHECKS = {'root': check_root, 'tree': check_tree, 'catches': check_catches}

if len(sys.argv) != 3 or sys.argv[1] not in CHECKS:
    sys.exit(__doc__)
if sys.argv[1] == 'catches' and sys.argv[2] not in MUTANTS:
    sys.exit('no mutant ' + sys.argv[2] + ': ' + ' '.join(MUTANTS))
problems = CHECKS[sys.argv[1]](sys.argv[2] if sys.argv[1] == 'catches' else os.path.abspath(sys.argv[2]))
for problem in problems:
    print(problem)
print(len(problems), 'problems')
sys.exit(1 if problems else 0)
