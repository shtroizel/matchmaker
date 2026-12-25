#!/usr/bin/env python3

'''
The bases of a root: what -l takes, what the shell's :bases, :base and :about say and do, what the terminal
windows "bases" and "about" show and do, and the base chosen last, the one line of <root>/state/chosen.
Started in a root that holds the program as bin/matchmaker and is the scenario's to write, the root a
test that writes or loads gets.

usage: bases_check.py <scenario> [<base>]

A scenario that opens a base is given the name of one the root holds, the tests' base. Every run goes
without a display. A window scenario runs the program in a terminal of the tests' driver, which lies
beside this script, and reads the screens the driver shows; every other run reads no input. Prints each
problem, then the number of problems. When the driver could not run it says what the driver needs and
exits with 77, as the driver did.
'''

import os
import re
import subprocess
import sys

scenario = sys.argv[1]
base = sys.argv[2] if len(sys.argv) > 2 else ''
root = os.getcwd()
program = os.path.join(root, 'bin', 'matchmaker')
chosen_file = os.path.join(root, 'state', 'chosen')
tools = os.path.dirname(os.path.abspath(__file__))
problems = []

NOTHING_OPEN = 'The number of books in the library is: 0\n'
OPEN = 'letter terms begin at index'
NO_BASE_YET = ', and no base yet: --bake=<base> bakes one'
TITLE = '> bases <'
COMPLETION = 'Completion \\('
ROWS_OF_ABOUT = 23
COLUMNS = 138


def run(*args):
    env = dict(os.environ)
    env.pop('DISPLAY', None)
    p = subprocess.run([program] + list(args), env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, timeout=60)
    return p.returncode, p.stdout.decode(errors='replace'), p.stderr.decode(errors='replace')


def expect(what, condition):
    if not condition:
        problems.append(what)


def finish():
    for problem in problems:
        print(problem)
    print(len(problems), 'problems')
    sys.exit(1 if problems else 0)


# Runs the program in a terminal of the driver's and gives the screens its show steps printed, each a list
# of rows. A run the driver fails ends the check
def drive(options, steps):
    env = dict(os.environ)
    env.pop('DISPLAY', None)
    command = [sys.executable, os.path.join(tools, 'curses_driver.py'), program] + options + ['--'] + steps
    try:
        p = subprocess.run(command, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=250)
    except subprocess.TimeoutExpired:
        problems.append(' '.join(options + steps) + ': the driver never ended')
        finish()
    out = p.stdout.decode(errors='replace')
    if p.returncode == 77:
        print(out, end='')
        sys.exit(77)
    if p.returncode != 0:
        problems.append(' '.join(options + steps) + ': ' + out)
        finish()
    rows = out.split('\n')[:-1]
    shows = steps.count('show')
    return [rows[i * len(rows) // shows:(i + 1) * len(rows) // shows] for i in range(shows)]


# The rows inside the window of a screen whose upper edge holds the title, from under that edge to above
# the window's lower edge. The title is a pattern, and no such window gives none
def window_rows(what, screen, title):
    top = [i for i, row in enumerate(screen) if re.search('q' + title + 'q', row)]
    bottom = [i for i, row in enumerate(screen) if top and i > top[0] and re.fullmatch('mq+j', row)]
    if len(top) != 1 or not bottom:
        problems.append('%s: the screen shows no window %s:\n%s' % (what, title, '\n'.join(screen)))
        return None
    return [row[1:-1] for row in screen[top[0] + 1:bottom[0]]]


# The window "bases" on a screen: its first rows are the lines given, and the rows under them hold the
# text the pattern matches, across as many rows as it takes, or nothing. It is the active window unless
# said otherwise
def expect_window(what, screen, lines, said='', active=True):
    inside = window_rows(what, screen, '> bases <' if active else '  bases  ')
    if inside is None:
        return
    listed = [row.rstrip() for row in inside[:len(lines)]]
    under = ''.join(inside[len(lines):]).strip()
    expect('%s: the window lists %r, not %r' % (what, listed, lines), listed == lines)
    expect('%s: under its lines the window says %r, which is not %r' % (what, under, said),
           re.fullmatch(said, under) is not None)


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


# what a command printed, its empty lines too: the lines after its echo, up to the next command's,
# without the empty lines that end them. None for a command that was not run
def printed_by(command, out):
    lines = out.split('\n')
    if '$ ' + command not in lines:
        return None
    printed = []
    for line in lines[lines.index('$ ' + command) + 1:]:
        if line.startswith('$ '):
            break
        printed.append(line)
    while printed and not printed[-1]:
        printed.pop()
    return printed


def expect_refused(args, line):
    status, out, err = run(*args)
    expect('%s: ended with %d and said %r, not with 1 and %r' % (' '.join(args), status, err, line),
           status == 1 and err == line + '\n')
    expect('%s: printed %r' % (' '.join(args), out), out == '')


def about(attributes):
    return ('# matchable text 1\n' + ''.join('attribute %s %s\n' % a for a in attributes) +
            'matchable basespec\n  names strings\n  property std::string sha256\none  sha256="0a"\ntwo\n')


# the lines of an about as the window "about" shows them, made here from the file line by line: each
# attribute as its name and its value in two columns, an empty line, each dataset with its values
def about_lines_here(path):
    attributes, datasets = [], []
    with open(path) as f:
        for line in f:
            line = line.rstrip('\n')
            if line.startswith('attribute '):
                attributes.append(line.split(' ', 2)[1:])
            elif line and line[0] not in '# ' and not line.startswith('matchable '):
                datasets.append(line.replace('"', ''))
    width = max(len(name) for name, value in attributes)
    return [name.ljust(width) + '  ' + value for name, value in attributes] + [''] + datasets


# lines as the rows of a window: a line longer than the window goes on in the next row
def as_rows(lines):
    rows = []
    for line in lines:
        rows.extend([line[i:i + COLUMNS] for i in range(0, len(line), COLUMNS)] or [''])
    return rows


# The window "about" on a screen: it is titled for the base, its first rows are the rows given, and the
# rows under them are empty. It is not the active window unless said otherwise
def expect_about(what, screen, name, rows, active=False):
    title = 'about ' + name if name else 'about'
    inside = window_rows(what, screen, ('> %s <' if active else '  %s  ') % re.escape(title))
    if inside is None:
        return
    shown = [row.rstrip() for row in inside]
    expect('%s: the window "about" has %d rows, not %d' % (what, len(shown), ROWS_OF_ABOUT),
           len(shown) == ROWS_OF_ABOUT)
    expected = rows + [''] * (len(shown) - len(rows))
    expect('%s: the window "about" shows %r, not %r' % (what, shown, expected), shown == expected)


# what about_check prints for a file
def read_by_the_reader(path):
    tool = os.path.join(tools, 'about_check')
    p = subprocess.run([tool, path], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60)
    return p.returncode, p.stdout.decode(errors='replace')


NOT_BAKED = 'the base %s is not baked yet: --bake=%s bakes it'
NO_ABOUT = 'the base %s has no about that can be read in its slot %s'


# what the shell's :about prints for a name, with the options given before it: for a base of the root the
# lines of its about, which the window "about" shows too
def expect_said(name, lines, *options):
    status, out, err = run(*options, '-n', '-c', ':about ' + name)
    printed = printed_by(':about ' + name, out)
    expect('%s :about %s printed %r and said %r with %d, not %r'
           % (' '.join(options), name, printed, err, status, lines),
           (status, printed, err) == (0, lines, ''))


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
    made = os.path.join(root, 'bases', 'made', 'B', 'about')
    write('bases/made/newest', 'B\n')
    write('bases/made/A/about', about([('base', 'made'), ('engine_version', '0.0.1')]))
    write('bases/made/B/about', '# matchable text 1\nattribute base made\nattribute engine_version 9.8.7\n'
          'attribute baked 2026-01-02T03:04:05Z\nmatchable basespec\n  names strings\n'
          '  property int8_t wall\n  property std::string sha256\n'
          'one  sha256="0a1b"\ntwo\nthree  wall=1  sha256="2c3d"\n')
    expected = ('attribute base made\nattribute engine_version 9.8.7\n'
                'attribute baked 2026-01-02T03:04:05Z\n'
                'dataset one\n    sha256 0a1b\ndataset two\ndataset three\n    wall 1\n    sha256 2c3d\n')
    status, said = read_by_the_reader(made)
    expect('the reader gave %r with %d, not %r' % (said, status, expected), (status, said) == (0, expected))
    expect('what is read here differs from that: %r' % read_here(made), read_here(made) == expected)

    lines = ['base            made', 'engine_version  9.8.7', 'baked           2026-01-02T03:04:05Z', '',
             'one  sha256=0a1b', 'two', 'three  wall=1  sha256=2c3d']
    expect_said('made', lines)
    expect('the lines made here differ from that: %r' % about_lines_here(made),
           about_lines_here(made) == lines)

    os.makedirs(os.path.join(root, 'bases', 'unbaked'))
    expect_said('unbaked', [NOT_BAKED % ('unbaked', 'unbaked')])
    write('bases/attributes/newest', 'A\n')
    write('bases/attributes/A/about', '# matchable text 1\nattribute engine_version 9.8.7\n')
    expect_said('attributes', ['engine_version  9.8.7'])
    write('bases/datasets/newest', 'A\n')
    write('bases/datasets/A/about', '# matchable text 1\nmatchable basespec\n  names strings\none\ntwo\n')
    expect_said('datasets', ['one', 'two'])
    write('bases/two words/newest', 'A\n')
    write('bases/two words/A/about', '# matchable text 1\nattribute engine_version 1.2.3\n')
    expect_said('two words', ['engine_version  1.2.3'])

    write('bases/missing/newest', 'A\n')
    os.makedirs(os.path.join(root, 'bases', 'missing', 'A'))
    write('bases/other/newest', 'A\n')
    write('bases/other/A/about', 'no matchable text\n')
    for name in ('missing', 'other'):
        status, said = read_by_the_reader(os.path.join(root, 'bases', name, 'A', 'about'))
        expect('the reader gave %r with %d for %s' % (said, status, name), (status, said) == (0, ''))
        expect_said(name, [NO_ABOUT % (name, 'A')])

    names = ', '.join(sorted(os.listdir(os.path.join(root, 'bases'))))
    for name in ('zzz', 'mad', 'bases/made'):
        expect_said(name, ['the root has no base named %s: its bases are %s' % (name, names)])
    status, out, err = run('-n', '-c', ':about', '-c', ':books')
    expect(':about with no name printed %r and said %r' % (printed_by(':about', out), err),
           printed_by(':about', out) == [] and err == '' and NOTHING_OPEN in out)
    expect(':about wrote the base chosen last: %r' % chosen(), chosen() is None)

    if base:
        folder = os.path.join(root, 'bases', base)
        with open(os.path.join(folder, 'newest')) as f:
            own = os.path.join(folder, f.read().strip(), 'about')
        status, said = read_by_the_reader(own)
        expect('the reader gave %r with %d for the about of %s, not %r'
               % (said, status, base, read_here(own)),
               status == 0 and said == read_here(own) and said.count('\n') > 12)
        expect_said(base, about_lines_here(own))
        status, out, err = run('-n', '-c', ':about ' + base, '-c', ':books')
        expect(':about opened the base: %r' % out[-200:], status == 0 and NOTHING_OPEN in out)
        expect_said('made', lines, '-l', base)
        status, out, err = run('-l', base, '-n', '-c', ':about made', '-c', ':len')
        expect('the open base did not stay open after :about of another: %r' % said_by(':len', out)[:2],
               status == 0 and OPEN in out)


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


NO_BASE_LINE = 'the root has no base yet: --bake=<base> bakes one'


# makes bases of each kind, and what is no base beside them, and gives the lines :bases prints for them
def make_bases():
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
    return ['  bare',
            '  old      engine 4.1.0',
            '  plain    baked 2025-06-07T08:09:10Z  engine 1.2.3',
            '  told     baked 2026-01-02T03:04:05Z  engine 9.8.7  debug',
            '  unbaked  not baked']


def listed():
    status, out, err = run('-n', '-c', ':bases')
    expect(':bases in a root with no base said %r %r' % (out, err),
           said_by(':bases', out) == [NO_BASE_LINE] and err == '')
    expect_said('zzz', ['the root has no base named zzz' + NO_BASE_YET])

    expected = make_bases()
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


# the window lists what :bases prints, with the base selected in its first row, and says under the lines
# why a base doesn't open, until the selection moves
def window_listed():
    screens = drive(['--tui-only'], ['wait:' + TITLE, 'show', 'key:RET', 'key:DOWN', 'show', 'key:ESC'])
    expect_window('in a root with no base', screens[0], [NO_BASE_LINE])
    expect_window('after Return and Down in a root with no base', screens[1], [NO_BASE_LINE])

    lines = make_bases()
    status, out, err = run('-n', '-c', ':bases')
    expect(':bases said %r, not %r' % (said_by(':bases', out), lines), said_by(':bases', out) == lines)
    screens = drive(['--tui-only'],
                    ['wait:' + TITLE, 'show', 'key:DOWN', 'key:DOWN', 'show'] + ['key:DOWN'] * 4 +
                    ['show', 'key:RET', 'wait:is not baked yet', 'show'] + ['key:UP'] * 6 +
                    ['show', 'key:RET', 'wait:doesn.t open: ', 'show', 'key:DOWN', 'show',
                     'text:,', 'wait:toggle help', 'show', 'key:ESC'])
    expect_window('at its opening', screens[0], lines)
    expect_window('two down', screens[1], lines[2:])
    expect_window('down past the last base', screens[2], lines[-1:])
    expect_window('after Return on a base not baked yet', screens[3], lines[-1:],
                  re.escape(NOT_BAKED % ('unbaked', 'unbaked')))
    expect_window('up past the first base', screens[4], lines)
    library = os.path.join(root, 'bases', 'bare', 'A', 'lib', 'matchmaker', 'libmatchmaker.so')
    expect_window('after Return on a base whose slot has no library', screens[5], lines,
                  re.escape('the base bare doesn\'t open: ' + library) + ': .+')
    expect_window('one down after it', screens[6], lines[1:])
    help_shown = '\n'.join(screens[7])
    expect('the help has no line for Return on a base:\n' + help_shown,
           re.search('open the selected base   Return', help_shown) is not None)
    expect('the help speaks of a search or a dictionary still:\n' + help_shown,
           re.search('search|dictionary', help_shown) is None)
    expect('a base that did not open was written as chosen: %r' % chosen(), chosen() is None)


# Return opens the base selected and writes it as the base chosen last, which the next start opens
def window_opens():
    back = ['key:SHIFT_LEFT', 'key:SHIFT_LEFT', 'wait:' + TITLE, 'show', 'key:ESC']
    screens = drive(['--tui-only'], ['wait:' + TITLE, 'show', 'key:RET', 'wait:' + COMPLETION] + back)
    expect_window('at a first start', screens[0], [own_line(' ', len(base))])
    expect_window('with the base opened there', screens[1], [own_line('*', len(base))])
    expect('the base chosen last is %r' % chosen(), chosen() == base + '\n')
    expect('state holds %r' % os.listdir(os.path.join(root, 'state')),
           os.listdir(os.path.join(root, 'state')) == ['chosen'])

    screens = drive(['--tui-only'], ['wait:' + COMPLETION] + back)
    expect_window('at a start with the base chosen', screens[0], [own_line('*', len(base))])


# the mark is where the open base is: a base that closes in the shell is marked no longer
def window_follows_shell():
    write('bases/broken/newest', 'A\n')
    os.makedirs(os.path.join(root, 'bases', 'broken', 'A', 'lib', 'matchmaker'))
    os.symlink('/dev/null', os.path.join(root, 'bases', 'broken', 'A', 'lib', 'matchmaker',
                                         'libmatchmaker.so'))
    width = max(len(base), len('broken'))

    def lines(mark):
        return [line for name, line in sorted([(base, own_line(mark, width)), ('broken', '  broken')])]

    screens = drive(['-l', base, '--tui-only'],
                    ['wait:' + COMPLETION, 'key:SHIFT_LEFT', 'key:SHIFT_LEFT', 'wait:' + TITLE, 'show',
                     'text:$', 'wait:enter :help', 'text::base broken', 'key:RET',
                     'wait:^the base broken doesn.t open: ', 'text::go words', 'key:RET',
                     'text:,', 'wait:toggle help', 'text:,', 'show', 'key:ESC'])
    expect_window('with the base open', screens[0], lines('*'))
    expect_window('with the base closed in the shell', screens[1], lines(' '))
    expect('the base chosen last is %r' % chosen(), chosen() is None)


# The window "about" lies under "bases" and holds the whole about of the base selected there, a line
# longer than the window going on in the next row. Arrow left and right move between the two windows, and
# the active one takes the other keys: "about" scrolls, and shows an about from its start again once
# another base is selected. It holds nothing once the root has no base
def window_about():
    screens = drive(['--tui-only'], ['wait:' + TITLE, 'show', 'key:RIGHT', 'show', 'key:RIGHT', 'show',
                                     'key:LEFT', 'show', 'key:LEFT', 'show', 'key:ESC'])
    edges = [(i, len(row)) for i, row in enumerate(screens[0]) if re.fullmatch('[lm]q.*q[kj]', row)]
    expect('in a root with no base: the windows\' edges lie at %r, not with "bases" in the rows 3 to 14 '
           'and "about" in the rows 15 to 39, each 140 columns wide' % edges,
           edges == [(3, 140), (14, 140), (15, 140), (39, 140)])
    turns = ['at its opening', 'after arrow right from "bases"', 'after arrow right from "about"',
             'after arrow left from "bases"', 'after arrow left from "about"']
    for turn, screen in zip(turns, screens):
        in_about = turn.endswith('from "bases"')
        expect_window(turn + ' in a root with no base', screen, [NO_BASE_LINE], active=not in_about)
        expect_about(turn + ' in a root with no base', screen, '', [], active=in_about)

    lines = make_bases()
    lines.insert(1, '  long')
    write('bases/long/newest', 'A\n')
    write('bases/long/A/about', about([('base', 'long'), ('wide', 'w' * 300)] +
                                      [('a%02d' % i, 'v%02d' % i) for i in range(1, 61)]))
    rows = as_rows(about_lines_here(os.path.join(root, 'bases', 'long', 'A', 'about')))
    expect('the about made here has %d rows, not 67 with one line in three of them' % len(rows),
           len(rows) == 67 and rows[1:4] == ['wide  ' + 'w' * 132, 'w' * 138, 'w' * 30])
    last = len(rows) - ROWS_OF_ABOUT

    screens = drive(['--tui-only'],
                    ['wait:' + TITLE, 'show', 'key:DOWN', 'show', 'key:DOWN', 'show', 'key:DOWN',
                     'key:DOWN', 'show', 'key:DOWN', 'show'] + ['key:UP'] * 4 +
                    ['key:RIGHT', 'show', 'key:DOWN', 'show', 'key:PAGE_DOWN', 'show', 'key:PAGE_DOWN',
                     'key:DOWN', 'show', 'key:PAGE_UP', 'show', 'key:HOME', 'key:UP', 'show', 'key:END',
                     'show', 'key:UP', 'show', 'key:RET', 'show', 'key:LEFT', 'show', 'key:DOWN', 'key:UP',
                     'show', 'text:,', 'wait:toggle help', 'show', 'text:,', 'sh:rm -r bases',
                     'key:SHIFT_RIGHT', 'wait:> Settings <', 'key:SHIFT_LEFT', 'wait:' + TITLE, 'show',
                     'key:ESC'])
    expect_window('at its opening', screens[0], lines)
    expect_about('for a base whose slot has no about', screens[0], 'bare', [NO_ABOUT % ('bare', 'A')])
    expect_about('for an about longer than the window', screens[1], 'long', rows[:ROWS_OF_ABOUT])
    expect_about('for an about with no base named', screens[2], 'old',
                 ['engine_version  4.1.0', '', 'one  sha256=0a', 'two'])
    expect_about('for the about of the slot newest names', screens[3], 'told',
                 ['base            told', 'engine_version  9.8.7', 'debug           1',
                  'baked           2026-01-02T03:04:05Z', '', 'one  sha256=0a', 'two'])
    expect_about('for a base not baked yet', screens[4], 'unbaked', [NOT_BAKED % ('unbaked', 'unbaked')])

    expect_window('after arrow right', screens[5], lines[1:], active=False)
    expect_about('after arrow right', screens[5], 'long', rows[:ROWS_OF_ABOUT], active=True)
    expect_window('after arrow down in "about"', screens[6], lines[1:], active=False)
    expect_about('one row down', screens[6], 'long', rows[1:1 + ROWS_OF_ABOUT], active=True)
    expect_about('a page down, which keeps one row', screens[7], 'long', rows[23:23 + ROWS_OF_ABOUT],
                 active=True)
    expect_about('down past its end', screens[8], 'long', rows[last:], active=True)
    expect_about('a page up', screens[9], 'long', rows[last - 22:last - 22 + ROWS_OF_ABOUT], active=True)
    expect_about('up past its start', screens[10], 'long', rows[:ROWS_OF_ABOUT], active=True)
    expect_about('at its end', screens[11], 'long', rows[last:], active=True)
    expect_about('one row up', screens[12], 'long', rows[last - 1:-1], active=True)
    expect_window('after Return in "about"', screens[13], lines[1:], active=False)
    expect_about('after Return in "about"', screens[13], 'long', rows[last - 1:-1], active=True)
    expect_window('after arrow left', screens[14], lines[1:])
    expect_about('after arrow left', screens[14], 'long', rows[last - 1:-1])
    expect_about('with the base selected again', screens[15], 'long', rows[:ROWS_OF_ABOUT])
    help_shown = '\n'.join(screens[16])
    for line in ('change window focus   arrow left/right',
                 'scroll "about"   arrow up/down, page up/down, home/end'):
        expect('the help has no line %r:\n%s' % (line, help_shown), line in help_shown)
    expect_window('with the bases gone', screens[17], [NO_BASE_LINE])
    expect_about('with the bases gone', screens[17], '', [])
    expect('a base was written as chosen: %r' % chosen(), chosen() is None)


# the whole about of the tests' base, before the base is opened and after
def window_own_about():
    folder = os.path.join(root, 'bases', base)
    with open(os.path.join(folder, 'newest')) as f:
        rows = as_rows(about_lines_here(os.path.join(folder, f.read().strip(), 'about')))
    last = max(0, len(rows) - ROWS_OF_ABOUT)
    screens = drive(['--tui-only'],
                    ['wait:' + TITLE, 'show', 'key:RIGHT', 'key:END', 'show', 'key:LEFT', 'key:RET',
                     'wait:' + COMPLETION, 'key:SHIFT_LEFT', 'key:SHIFT_LEFT', 'wait:' + TITLE, 'show',
                     'key:ESC'])
    expect('the about of %s has %d rows: too few to hold a base whole' % (base, len(rows)), len(rows) > 12)
    expect_about('at a first start', screens[0], base, rows[:ROWS_OF_ABOUT])
    expect_about('at its end', screens[1], base, rows[last:], active=True)
    expect_window('with the base opened', screens[2], [own_line('*', len(base))])
    expect_about('with the base opened', screens[2], base, rows[:ROWS_OF_ABOUT])


{
    'about': about_scenario,
    'refusals': refusals,
    'listed': listed,
    'chosen_gone': chosen_gone,
    'opens': opens,
    'chosen': chosen_scenario,
    'stays_open': stays_open,
    'window_listed': window_listed,
    'window_opens': window_opens,
    'window_follows_shell': window_follows_shell,
    'window_about': window_about,
    'window_own_about': window_own_about,
}[scenario]()
finish()
