#!/usr/bin/env python3

'''
The bases of a root: what -l takes, what the shell's :bases and :base say and do, and the base chosen
last, the one line of <root>/state/chosen. Started in a root that holds the program as bin/matchmaker and
is the scenario's to write, the root a test that writes or loads gets.

usage: bases_check.py <scenario> [<base>]

A scenario that opens a base is given the name of one the root holds, the tests' base. Every run goes
without a display and reads no input. Prints each problem, then the number of problems.
'''

import os
import subprocess
import sys

scenario = sys.argv[1]
base = sys.argv[2] if len(sys.argv) > 2 else ''
root = os.getcwd()
program = os.path.join(root, 'bin', 'matchmaker')
chosen_file = os.path.join(root, 'state', 'chosen')
problems = []

NOTHING_OPEN = 'The number of books in the library is: 0\n'
OPEN = 'letter terms begin at index'
NO_BASE_YET = ', and no base yet: --bake=<base> bakes one'


def run(*args):
    env = dict(os.environ)
    env.pop('DISPLAY', None)
    p = subprocess.run([program] + list(args), env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, timeout=60)
    return p.returncode, p.stdout.decode(errors='replace'), p.stderr.decode(errors='replace')


def expect(what, condition):
    if not condition:
        problems.append(what)


def write(path, text):
    os.makedirs(os.path.dirname(os.path.join(root, path)), exist_ok=True)
    with open(os.path.join(root, path), 'w') as f:
        f.write(text)


def chosen():
    if not os.path.exists(chosen_file):
        return None
    with open(chosen_file) as f:
        return f.read()


# what a command printed: the lines after its echo, up to the next command's
def said_by(command, out):
    lines = out.split('\n')
    if '$ ' + command not in lines:
        return []
    said = []
    for line in lines[lines.index('$ ' + command) + 1:]:
        if line.startswith('$ '):
            break
        if line:
            said.append(line)
    return said


def expect_refused(args, line):
    status, out, err = run(*args)
    expect('%s: ended with %d and said %r, not with 1 and %r' % (' '.join(args), status, err, line),
           status == 1 and err == line + '\n')
    expect('%s: printed %r' % (' '.join(args), out), out == '')


def about(attributes):
    return ('# matchable text 1\n' + ''.join('attribute %s %s\n' % a for a in attributes) +
            'matchable basespec\n  names strings\n  property std::string sha256\none  sha256="0a"\ntwo\n')


# what about_check prints for a file
def read_by_the_reader(path):
    tool = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'about_check')
    p = subprocess.run([tool, path], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60)
    return p.returncode, p.stdout.decode(errors='replace')


# what an about holds, read here line by line, as about_check prints it
def read_here(path):
    lines = []
    with open(path) as f:
        for line in f:
            line = line.rstrip('\n')
            if line.startswith('attribute '):
                lines.append(line)
            elif line and line[0] not in '# ' and not line.startswith('matchable '):
                pieces = line.split('  ')
                lines.append('dataset ' + pieces[0])
                for piece in pieces[1:]:
                    name, value = piece.split('=', 1)
                    lines.append('    ' + name + ' ' + value.strip('"'))
    return ''.join(line + '\n' for line in lines)


def about_scenario():
    made = os.path.join(root, 'made', 'about')
    write('made/about', '# matchable text 1\nattribute base made\nattribute engine_version 9.8.7\n'
          'attribute baked 2026-01-02T03:04:05Z\nmatchable basespec\n  names strings\n'
          '  property int8_t wall\n  property std::string sha256\n'
          'one  sha256="0a1b"\ntwo\nthree  wall=1  sha256="2c3d"\n')
    expected = ('attribute base made\nattribute engine_version 9.8.7\n'
                'attribute baked 2026-01-02T03:04:05Z\n'
                'dataset one\n    sha256 0a1b\ndataset two\ndataset three\n    wall 1\n    sha256 2c3d\n')
    status, said = read_by_the_reader(made)
    expect('the reader gave %r with %d, not %r' % (said, status, expected), (status, said) == (0, expected))
    expect('what is read here differs from that: %r' % read_here(made), read_here(made) == expected)

    write('made/other', 'no matchable text\n')
    for path in ('made/missing', 'made/other'):
        status, said = read_by_the_reader(os.path.join(root, path))
        expect('the reader gave %r with %d for %s' % (said, status, path), (status, said) == (0, ''))

    if base:
        folder = os.path.join(root, 'bases', base)
        with open(os.path.join(folder, 'newest')) as f:
            own = os.path.join(folder, f.read().strip(), 'about')
        status, said = read_by_the_reader(own)
        expect('the reader gave %r with %d for the about of %s, not %r'
               % (said, status, base, read_here(own)),
               status == 0 and said == read_here(own) and said.count('\n') > 12)


def refusals():
    for value in ('/elsewhere/lib/matchmaker/libmatchmaker.so', 'bases/all', '.all', ''):
        expect_refused(['-l', value, '-n', '-c', ':len'],
                       '-l takes the name of a base, a folder of <root>/bases: ' + value + ' is no name')
    expect_refused(['-l', 'zzz', '-n', '-c', ':len'], 'the root has no base named zzz' + NO_BASE_YET)

    os.makedirs(os.path.join(root, 'bases', 'b'))
    os.makedirs(os.path.join(root, 'bases', 'a'))
    write('bases/note', 'a file is no base\n')
    expect_refused(['-l', 'zzz', '-n', '-c', ':len'], 'the root has no base named zzz: its bases are a, b')
    expect_refused(['-l', 'note', '-n', '-c', ':len'],
                   'the root has no base named note: its bases are a, b')
    expect_refused(['-l', 'a', '-n', '-c', ':len'], 'the base a is not baked yet: --bake=a bakes it')
    write('bases/b/newest', 'C\n')
    expect_refused(['-l', 'b', '-n', '-c', ':len'], 'the base b is not baked yet: --bake=b bakes it')

    write('bases/b/newest', 'A\n')
    library = os.path.join(root, 'bases', 'b', 'A', 'lib', 'matchmaker', 'libmatchmaker.so')
    status, out, err = run('-l', 'b', '-n', '-c', ':len')
    expect('-l b with no library in its slot: ended with %d and said %r' % (status, err),
           status == 1 and err.startswith('the base b doesn\'t open: ') and library in err and
           err.count('\n') == 1 and out == '')

    status, out, err = run('-n', '-c', ':base zzz', '-c', ':base /elsewhere/b', '-c', ':books')
    expect(':base zzz: ended with %d and said %r' % (status, err), status == 0 and err == '')
    expect(':base zzz said %r' % said_by(':base zzz', out),
           said_by(':base zzz', out) == ['the root has no base named zzz: its bases are a, b'])
    expect(':base /elsewhere/b said %r' % said_by(':base /elsewhere/b', out),
           said_by(':base /elsewhere/b', out) ==
           ['the root has no base named /elsewhere/b: its bases are a, b'])
    expect('the run did not go on after a :base that opened nothing: %r' % out, NOTHING_OPEN in out)
    expect('a base that did not open was written as chosen: %r' % chosen(), chosen() is None)


def listed():
    status, out, err = run('-n', '-c', ':bases')
    expect(':bases in a root with no base said %r %r' % (out, err),
           said_by(':bases', out) == ['the root has no base yet: --bake=<base> bakes one'] and err == '')

    os.makedirs(os.path.join(root, 'bases', 'unbaked'))
    os.makedirs(os.path.join(root, 'bases', '.hidden'))
    write('bases/note', 'a file is no base\n')
    write('bases/bare/newest', 'A\n')
    os.makedirs(os.path.join(root, 'bases', 'bare', 'A'))
    write('bases/told/newest', 'B\n')
    write('bases/told/A/about', about([('base', 'told'), ('engine_version', '0.0.1'), ('debug', '0'),
                                       ('baked', '2001-01-01T01:01:01Z')]))
    write('bases/told/B/about', about([('base', 'told'), ('engine_version', '9.8.7'), ('debug', '1'),
                                       ('baked', '2026-01-02T03:04:05Z')]))
    write('bases/plain/newest', 'A\n')
    write('bases/plain/A/about', about([('engine_version', '1.2.3'), ('debug', '0'),
                                        ('baked', '2025-06-07T08:09:10Z')]))
    write('bases/old/newest', 'A\n')
    write('bases/old/A/about', about([('engine_version', '4.1.0')]))
    expected = ['  bare',
                '  old      engine 4.1.0',
                '  plain    baked 2025-06-07T08:09:10Z  engine 1.2.3',
                '  told     baked 2026-01-02T03:04:05Z  engine 9.8.7  debug',
                '  unbaked  not baked']
    status, out, err = run('-n', '-c', ':bases')
    expect(':bases said %r %r, not %r' % (said_by(':bases', out), err, expected),
           said_by(':bases', out) == expected and err == '' and status == 0)


def chosen_gone():
    write('state/chosen', 'gone\n')
    status, out, err = run('-n', '-c', ':books')
    line = 'the base chosen last is not open: the root has no base named gone' + NO_BASE_YET + '\n'
    expect('a start whose chosen base is gone ended with %d and said %r, not %r' % (status, err, line),
           status == 0 and err == line)
    expect('it did not go on with nothing open: %r' % out, NOTHING_OPEN in out)
    expect('it changed the base chosen last to %r' % chosen(), chosen() == 'gone\n')


def opens():
    status, out, err = run('-l', base, '-n', '-c', ':len')
    expect('-l %s ended with %d and said %r %r' % (base, status, out[:200], err),
           status == 0 and OPEN in out and err == '')
    expect('-l wrote the base chosen last: %r' % chosen(), chosen() is None)

    write('state/chosen', 'another\n')
    status, out, err = run('-l', base, '-n', '-c', ':len')
    expect('-l %s with another base chosen ended with %d and said %r %r' % (base, status, out[:200], err),
           status == 0 and OPEN in out and err == '')
    expect('-l changed the base chosen last to %r' % chosen(), chosen() == 'another\n')


# the line :bases prints for the tests' base when it is open, from the about of the slot its newest names
def own_line(mark, width):
    folder = os.path.join(root, 'bases', base)
    with open(os.path.join(folder, 'newest')) as f:
        slot = f.read().strip()
    says = {}
    with open(os.path.join(folder, slot, 'about')) as f:
        for line in f:
            if line.startswith('attribute '):
                _, name, value = line.rstrip('\n').split(' ', 2)
                says[name] = value
    said = ['baked ' + says['baked'], 'engine ' + says['engine_version']]
    if says['debug'] == '1':
        said.append('debug')
    return mark + ' ' + base.ljust(width) + '  ' + '  '.join(said)


def chosen_scenario():
    status, out, err = run('-n', '-c', ':books')
    expect('a first start ended with %d and said %r %r' % (status, out, err),
           status == 0 and NOTHING_OPEN in out and err == '')

    status, out, err = run('-n', '-c', ':base ' + base, '-c', ':len', '-c', ':bases')
    expect(':base %s ended with %d and said %r %r' % (base, status, said_by(':base ' + base, out), err),
           status == 0 and err == '' and said_by(':base ' + base, out) == ['the base %s is open' % base])
    expect('the base was not open after :base: %r' % said_by(':len', out)[:2], OPEN in out)
    expect(':bases said %r, not %r' % (said_by(':bases', out), [own_line('*', len(base))]),
           said_by(':bases', out) == [own_line('*', len(base))])
    expect('the base chosen last is %r' % chosen(), chosen() == base + '\n')
    expect('state holds %r' % os.listdir(os.path.join(root, 'state')),
           os.listdir(os.path.join(root, 'state')) == ['chosen'])

    status, out, err = run('-n', '-c', ':len')
    expect('a start with %s chosen ended with %d and said %r %r' % (base, status, out[:200], err),
           status == 0 and OPEN in out and err == '')

    other = base + '_again'
    os.symlink(os.path.realpath(os.path.join(root, 'bases', base)), os.path.join(root, 'bases', other))
    status, out, err = run('-n', '-c', ':base ' + other, '-c', ':bases')
    expect(':base %s ended with %d and said %r' % (other, status, err), status == 0 and err == '')
    lines = said_by(':bases', out)
    expect(':bases marks %r' % lines,
           len(lines) == 2 and lines[0].startswith('  ' + base + ' ') and lines[1].startswith('* ' + other))
    expect('the base chosen last is %r' % chosen(), chosen() == other + '\n')

    status, out, err = run('-l', base, '-n', '-c', ':bases')
    lines = said_by(':bases', out)
    expect('-l %s: :bases marks %r' % (base, lines),
           len(lines) == 2 and lines[0] == own_line('*', len(other)) and lines[1].startswith('  ' + other))
    expect('-l changed the base chosen last to %r' % chosen(), chosen() == other + '\n')


def stays_open():
    status, out, err = run('-l', base, '-n', '-c', ':base nope', '-c', ':len')
    expect(':base nope said %r %r' % (said_by(':base nope', out), err),
           said_by(':base nope', out) == ['the root has no base named nope: its bases are ' + base])
    expect('the open base did not stay open: %r' % said_by(':len', out)[:2], status == 0 and OPEN in out)
    expect('a base that did not open was written as chosen: %r' % chosen(), chosen() is None)

    write('bases/broken/newest', 'A\n')
    os.makedirs(os.path.join(root, 'bases', 'broken', 'A', 'lib', 'matchmaker'))
    os.symlink('/dev/null', os.path.join(root, 'bases', 'broken', 'A', 'lib', 'matchmaker',
                                         'libmatchmaker.so'))
    write('state/chosen', 'broken\n')
    status, out, err = run('-n', '-c', ':books')
    start = 'the base chosen last is not open: the base broken doesn\'t open: '
    expect('a start whose chosen base does not open ended with %d and said %r' % (status, err),
           status == 0 and err.startswith(start) and err.count('\n') == 1)
    expect('it did not go on with nothing open: %r' % out, NOTHING_OPEN in out)
    expect('it changed the base chosen last to %r' % chosen(), chosen() == 'broken\n')

    status, out, err = run('-l', 'broken', '-n', '-c', ':books')
    expect('-l broken ended with %d and said %r %r' % (status, out, err),
           status == 1 and out == '' and err.startswith('the base broken doesn\'t open: '))


{
    'about': about_scenario,
    'refusals': refusals,
    'listed': listed,
    'chosen_gone': chosen_gone,
    'opens': opens,
    'chosen': chosen_scenario,
    'stays_open': stays_open,
}[scenario]()
for problem in problems:
    print(problem)
print(len(problems), 'problems')
sys.exit(1 if problems else 0)
