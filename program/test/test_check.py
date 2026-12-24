#!/usr/bin/env python3

'''
The program's --test and --tests, on tests made for the check.

usage: test_check.py <scenario>

Started in a root that holds the program as bin/matchmaker and is the check's to write: the root a test
that writes gets. The scenario gives that root tests of its own, <root>/tests, with a CTestTestfile.cmake
and this folder's run_test.sh as their tools/run_test.sh, then starts the program on them. Prints each
problem, then the number of problems.
'''

import os
import shutil
import stat
import subprocess
import sys

scenario = sys.argv[1]
root = os.getcwd()
program = os.path.join(root, 'bin', 'matchmaker')
tests = os.path.join(root, 'tests')
problems = []

# name: (reads or writes, the shell command, the properties ctest gets)
PASSES = {'passes': ('reads', 'echo passes says one; echo passes says two',
                     {'LABELS': 'quick;spoken', 'PASS_REGULAR_EXPRESSION': 'says two'})}
WRITES = {'writes_and_passes': ('writes', 'echo made > made_here', {'LABELS': 'quick'})}
FAILS = {'fails': ('writes', 'echo left > left_here; echo fails says so; exit 3', {'LABELS': 'slow'})}
NOT_RUN = {'not_run': ('reads', 'echo looked for it; echo needs a thing that is not here; exit 77',
                       {'LABELS': 'slow', 'SKIP_RETURN_CODE': '77'})}


def fixture(held, raw=''):
    shutil.rmtree(tests, ignore_errors=True)
    os.makedirs(os.path.join(tests, 'tools'))
    wrapper = os.path.join(os.path.dirname(os.path.realpath(__file__)), 'run_test.sh')
    shutil.copy2(wrapper, os.path.join(tests, 'tools', 'run_test.sh'))
    with open(os.path.join(tests, 'CTestTestfile.cmake'), 'w') as out:
        for name, (kind, command, properties) in held.items():
            out.write('add_test(' + name + ' tools/run_test.sh ' + kind + ' ' + name + ' sh -c [==[' +
                      command + ']==])\n')
            for key, value in properties.items():
                out.write('set_tests_properties(' + name + ' PROPERTIES ' + key + ' [==[' + value +
                          ']==])\n')
        out.write(raw)


def start(*arguments, env=None):
    done = subprocess.run([program] + list(arguments), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          env=env, timeout=120)
    return done.stdout.decode(errors='replace'), done.returncode


def expect(what, ok, shown=''):
    if not ok:
        problems.append(what + (':\n' + shown if shown else ''))


def expect_run(arguments, status, lines, absent=(), env=None):
    said, ended = start(*arguments, env=env)
    run = ' '.join(arguments)
    expect(run + ' should end with ' + str(status) + ', ended with ' + str(ended), ended == status, said)
    for line in lines:
        expect(run + ' should say the line "' + line + '"', line in said.splitlines(), said)
    for text in absent:
        expect(run + ' should not say "' + text + '"', text not in said, said)
    return said


def held(*path):
    try:
        with open(os.path.join(tests, *path)) as file:
            return file.read()
    except OSError:
        return None


def there(*path):
    return os.path.lexists(os.path.join(tests, *path))


def passed(name, count):
    return count.rjust(9) + '  passed   ' + name


def failed(name, count=None):
    return ('' if count is None else count.rjust(9) + '  ') + 'failed   ' + name


def not_run(name, needs, count=None):
    return ('' if count is None else count.rjust(9) + '  ') + 'not run  ' + name + ': ' + needs


def kept():
    return ['each test\'s output is kept in ' + os.path.join(tests, '<test>', 'log', 'output')]


if scenario == 'pass':
    # every test ran and passed: 0, a line per test, the counts, each test's output in its log, and what
    # a test wrote gone
    fixture({**PASSES, **WRITES})
    said = expect_run(['--test', '-j', '1'], 0,
                      [passed('passes', '1/2'), passed('writes_and_passes', '2/2'),
                       '2 passed, 0 failed, 0 not run'] + kept(),
                      absent=['keeps its root'])
    expect('the log of passes should hold what it printed',
           held('passes', 'log', 'output') == 'passes says one\npasses says two\n',
           str(held('passes', 'log', 'output')))
    expect('the root of a test that passed should be gone', not there('writes_and_passes', 'work'))
    expect('the results should be kept', there('results.xml'))

elif scenario == 'fail':
    # a test that failed: 1, it is named again at the close, and its root stays until it starts again
    fixture({**PASSES, **FAILS, **WRITES})
    work = os.path.join(tests, '<test>', 'work')
    for again in range(2):
        expect_run(['--test', '-j', '1'], 1,
                   [passed('passes', '1/3'), failed('fails', '2/3'), passed('writes_and_passes', '3/3'),
                    '2 passed, 1 failed, 0 not run', failed('fails'),
                    'a failed test that writes keeps its root in ' + work] + kept())
        expect('the root of a test that failed should stay', held('fails', 'work', 'left_here') == 'left\n')
        expect('the root of a test that failed should be made anew when it starts again',
               not there('fails', 'work', 'planted'))
        expect('the root of a test that passed should be gone', not there('writes_and_passes', 'work'))
        expect('the log of fails should hold what it printed',
               held('fails', 'log', 'output') == 'fails says so\n', str(held('fails', 'log', 'output')))
        with open(os.path.join(tests, 'fails', 'work', 'planted'), 'w') as planted:
            planted.write('by the check\n')

elif scenario == 'not_run':
    # a test that could not run: 2, and it is named with the last line it printed, what it needs
    fixture({**PASSES, **NOT_RUN})
    needs = 'needs a thing that is not here'
    expect_run(['--test', '-j', '1'], 2,
               [passed('passes', '1/2'), not_run('not_run', needs, '2/2'), '1 passed, 0 failed, 1 not run',
                not_run('not_run', needs)] + kept(),
               absent=['keeps its root'])

elif scenario == 'fail_and_not_run':
    # a failure counts before a test that could not run
    fixture({**PASSES, **FAILS, **NOT_RUN})
    expect_run(['--test'], 1, ['1 passed, 1 failed, 1 not run', failed('fails'),
                               not_run('not_run', 'needs a thing that is not here')])

elif scenario == 'part':
    # --test=<which> runs the test of that name, or the tests of that label, and no other
    fixture({**PASSES, **FAILS, **WRITES, **NOT_RUN})
    expect_run(['--test=passes'], 0, [passed('passes', '1/1'), '1 passed, 0 failed, 0 not run'])
    expect('--test=passes should run passes alone',
           sorted(name for name in os.listdir(tests) if there(name, 'log')) == ['passes'],
           str(os.listdir(tests)))
    expect_run(['--test=quick', '-j', '1'], 0, [passed('passes', '1/2'), passed('writes_and_passes', '2/2'),
                                                '2 passed, 0 failed, 0 not run'])
    expect('--test=quick should start no test of another label', not there('fails'))
    expect_run(['--test=slow'], 1, ['0 passed, 1 failed, 1 not run'])
    said = expect_run(['--test=nowhere'], 1, [])
    expect('--test=nowhere should say that nothing has that name',
           said == 'no test and no label nowhere among the tests in ' + tests + ': --tests lists them\n',
           said)

elif scenario == 'listed':
    # --tests lists each test in the file's order, with its labels
    fixture({**PASSES, **FAILS, 'bare': ('reads', 'true', {})})
    said, ended = start('--tests')
    expect('--tests should end with 0 and list the tests',
           (said, ended) == ('passes  quick spoken\nfails   slow\nbare\n', 0), said)
    expect('--tests should start no test', not there('passes'))

elif scenario == 'work_root':
    # a test that writes starts in a root of its own that holds the root's program and its toolchain, a
    # test that reads starts in the root, and each is left in its own folder
    if not os.path.lexists('toolchain'):
        os.mkdir('toolchain')
    fixture({'writes': ('writes', 'pwd; readlink toolchain; exit 1', {}), 'reads': ('reads', 'pwd', {})})
    expect_run(['--test'], 1, ['1 passed, 1 failed, 0 not run'])
    expect('a test that reads should start in the root', held('reads', 'log', 'output') == root + '\n',
           str(held('reads', 'log', 'output')))
    work = os.path.join(tests, 'writes', 'work')
    expect('a test that writes should start in its own root, which holds a link to the toolchain',
           held('writes', 'log', 'output') == work + '\n' + os.path.join(root, 'toolchain') + '\n',
           str(held('writes', 'log', 'output')))
    own = os.path.join(work, 'bin', 'matchmaker')
    expect('the root of a test that writes should hold the program as a hard link',
           os.path.isfile(own) and os.path.samefile(own, program) and not os.path.islink(own))
    expect('a test that reads should get no root of its own', not there('reads', 'work'))

elif scenario == 'name_is_a_folder':
    # a test's folder is made anew at its start, so the wrapper takes a name alone: one that leads
    # elsewhere fails, with what lies there kept. The program removes the root of a test that did not
    # fail, and leaves what such a name leads to as well
    for folder in ('log', 'work'):
        os.makedirs(os.path.join(root, 'kept', folder))
    fixture({}, 'add_test(climbs tools/run_test.sh writes ../kept sh -c [==[echo ran > ran_here]==])\n'
                'add_test(../kept /bin/sh -c true)\n')
    expect_run(['--test', '-j', '1'], 1, [failed('climbs', '1/2'), passed('../kept', '2/2'),
                                          '1 passed, 1 failed, 0 not run'])
    for folder in ('log', 'work'):
        expect('kept/' + folder + ' should be there still',
               os.path.isdir(os.path.join(root, 'kept', folder)))
    expect('the test\'s command should not have run', not os.path.lexists(os.path.join(root, 'ran_here')))


elif scenario == 'timeout':

    # a test that takes longer than its time is stopped and has failed, and its log holds what it printed
    fixture({'slow': ('reads', 'echo started; sleep 60; echo never', {'TIMEOUT': '1'})})
    expect_run(['--test'], 1, [failed('slow: took longer than its time', '1/1'),
                               '0 passed, 1 failed, 0 not run', failed('slow: took longer than its time')])

    expect('the log of a test that was stopped should hold what it printed',
           held('slow', 'log', 'output') == 'started\n', str(held('slow', 'log', 'output')))

elif scenario == 'not_started':
    # a test whose program is missing, and one whose fixture failed, never start and have failed
    fixture({'setup': ('reads', 'exit 1', {'FIXTURES_SETUP': 'made'}),
             'needs_setup': ('reads', 'true', {'FIXTURES_REQUIRED': 'made'})},
            raw='add_test(lost tools/not_there)\n')
    expect_run(['--test', '-j', '1'], 1,
               [failed('setup', '1/3'), failed('needs_setup', '2/3'), failed('lost', '3/3'),
                '0 passed, 3 failed, 0 not run', failed('setup'),
                failed('needs_setup: Fixture dependency failed'),
                failed('lost: Unable to find executable')],
               absent=['Errors while running CTest', '--rerun-failed'])

elif scenario == 'one_at_a_time':
    # -j 1 runs one test at a time: neither of two tests finds the other's folder
    command = 'mkdir ../../meeting 2> /dev/null || echo met; sleep 0.5; rmdir ../../meeting'
    fixture({'one': ('writes', command, {'FAIL_REGULAR_EXPRESSION': 'met'}),
             'other': ('writes', command, {'FAIL_REGULAR_EXPRESSION': 'met'})})
    expect_run(['-j', '1', '--test'], 0, ['2 passed, 0 failed, 0 not run'])
    expect_run(['--jobs=1', '--test'], 0, ['2 passed, 0 failed, 0 not run'])

elif scenario == 'no_tests':
    # a root with no CTestTestfile.cmake, one whose file holds no test, and one whose file ctest can't read
    shutil.rmtree(tests, ignore_errors=True)
    no_file = 'no CTestTestfile.cmake in ' + tests + ': the program\'s install writes it\n'
    for option in ['--test', '--tests']:
        said, ended = start(option)
        expect(option + ' with no CTestTestfile.cmake should say so and end with 1',
               (said, ended) == (no_file, 1), said)
    fixture({})
    empty = 'ctest reads no test from ' + os.path.join(tests, 'CTestTestfile.cmake') + '\n'
    for option in ['--test', '--tests']:
        said, ended = start(option)
        expect(option + ' with a CTestTestfile.cmake that holds no test should say so and end with 1',
               (said, ended) == (empty, 1), said)
    fixture({}, raw='add_test(unfinished\n')
    unread = 'ctest did not name the tests in ' + tests + ': ctest --show-only=json-v1 there says why'
    for option in ['--test', '--tests']:
        said, ended = start(option)
        expect(option + ' with a CTestTestfile.cmake ctest can\'t read should say so last and end with 1',
               ended == 1 and said.splitlines()[-1:] == [unread], said)

elif scenario == 'needs_ctest':
    # with no ctest, or one that writes no results, no test could run: 2, with what is needed
    fixture(PASSES)
    needs = 'the root\'s tests could not run: they need ctest 3.21 or newer, which comes with cmake, and '
    fake = os.path.join(root, 'fake')
    shutil.rmtree(fake, ignore_errors=True)
    os.mkdir(fake)
    said, ended = start('--test', env={'PATH': fake})
    expect('--test with no ctest should say so and end with 2',
           (said, ended) == (needs + 'no ctest is on the PATH\n', 2), said)
    said, ended = start('--tests', env={'PATH': fake})
    expect('--tests with no ctest should say so and end with 1',
           (said, ended) == ('no ctest is on the PATH: it comes with cmake, and it reads the root\'s '
                             'tests\n', 1), said)
    with open(os.path.join(fake, 'ctest'), 'w') as ctest:
        ctest.write('#!/bin/sh\necho ctest version 3.20.6\n')
    os.chmod(os.path.join(fake, 'ctest'), stat.S_IRWXU)
    said, ended = start('--test', env={'PATH': fake + os.pathsep + os.environ['PATH']})
    expect('--test with an older ctest should say so and end with 2',
           (said, ended) == (needs + 'this is ctest version 3.20.6\n', 2), said)
    expect('no test should have started', not there('passes'))

elif scenario == 'refusals':
    # what the program refuses of these options before it starts anything
    fixture(PASSES)
    for arguments, refusal in [
            (['--test', '--tests'], '--test and --tests together: choose one'),
            (['--test', '--bake=q'], '--test and --bake together: the root\'s tests and a library\'s build '
                                      'are each a start of their own'),
            (['--tests', '--bake=q'], '--tests and --bake together: the root\'s tests and a library\'s '
                                       'build are each a start of their own'),
            (['--test='], '--test= names no part of the tests: a label or a test\'s name follows the ='),
            (['-j', '2'], '--jobs is for building a library or for the root\'s tests: --bake=<base> or '
                          '--test asks for one'),
            (['--tests', '-j', '2'], '--jobs is for building a library or for the root\'s tests: '
                                     '--bake=<base> or --test asks for one'),
            (['--test', '-j', '0'], '--jobs must be a whole number of at least 1'),
            (['--test', '--debug'], '--debug is for building a library: --bake=<base> asks for one'),
            (['--tests', 'passes'], 'invalid argument: passes'),
            (['--test', 'passes'], 'invalid argument: passes')]:
        said, ended = start(*arguments)
        expect(' '.join(arguments) + ' should end with 1 and say first: ' + refusal,
               ended == 1 and said.splitlines()[:1] == [refusal], said)
    expect('a refusal should start no test', not there('passes'))

else:
    problems.append('no scenario ' + scenario)

for problem in problems:
    print(problem)
print(str(len(problems)) + ' problems')
sys.exit(1 if problems else 0)
