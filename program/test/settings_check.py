#!/usr/bin/env python3

'''
The interface open at exit, saved in the settings file of the program's root and opened at the next start
with no option. Started in a root that holds the program as bin/matchmaker and is the scenario's to write,
the root a test that writes gets, so the settings file is the file settings where it starts.

usage: settings_check.py <scenario> <curses_driver.py> <x_keys or -> <ncurses 0|1> <fltk 0|1>
                         [program args...]

Runs that open the window use the display in DISPLAY, and every other run goes without one. Prints each
problem, then the number of problems. When the driver could not run it says what the driver needs and exits
with 77, as the driver did.
'''

import os
import re
import shutil
import subprocess
import sys

scenario, driver, x_keys = sys.argv[1:4]
ncurses = sys.argv[4] == '1'
fltk = sys.argv[5] == '1'
args = sys.argv[6:]
work = os.getcwd()
program = os.path.join(work, 'bin', 'matchmaker')
problems = []

SHELL = ['wait:enter :help', 'text::q', 'key:RET']
TERMINAL_WINDOWS = ['wait:Completion \\(', 'key:ESC']


def env(display):
    e = dict(os.environ)
    if not display:
        e.pop('DISPLAY', None)
    return e


# the root and its program, or a copy of the program in another folder of the root than its bin
def root(folder='bin'):
    if folder == 'bin':
        return work, program
    os.makedirs(os.path.join(work, folder))
    return work, shutil.copy2(program, os.path.join(work, folder, 'matchmaker'))


def drive(exe, options, steps, display=False):
    run = ' '.join(options + steps)
    try:
        p = subprocess.run([sys.executable, driver, exe] + args + options + ['--'] + steps,
                           env=env(display), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=400)
    except subprocess.TimeoutExpired:
        problems.append(run + ': the driver never ended')
        return
    if p.returncode == 77:
        print(p.stdout.decode(errors='replace'), end='')
        sys.exit(77)

    if p.returncode != 0:
        problems.append(run + ': ' + p.stdout.decode(errors='replace'))


def batch(exe, options, stdin):
    subprocess.run([exe] + args + options, input=stdin.encode(), env=env(False), stdout=subprocess.DEVNULL,
                   stderr=subprocess.DEVNULL, timeout=120)


# runs the program with no terminal on the display, and closes its window
def window(exe):
    p = subprocess.Popen([exe] + args, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                         stderr=subprocess.DEVNULL, env=env(True))
    shown = subprocess.run([x_keys, 'dig deeper', 'close'], timeout=60).returncode == 0
    try:
        p.wait(timeout=60)
    except subprocess.TimeoutExpired:
        p.kill()
        p.wait()
        problems.append('closing the window left the program running')
    return shown


def expect_saved(r, name):
    path = os.path.join(r, 'settings')
    text = open(path).read() if os.path.exists(path) else ''
    if not re.search('^cur_interface +value="' + name + '"$', text, re.M):
        problems.append('settings should hold ' + name + ', holds:\n' + text)


def expect_none(r):
    if os.path.exists(os.path.join(r, 'settings')):
        problems.append('a settings file was written:\n' + open(os.path.join(r, 'settings')).read())


# what a terminal with no display and nothing saved opens: its steps, and the name saved
def start_rule():
    return (TERMINAL_WINDOWS, 'Words') if ncurses else (SHELL, 'Shell')


if scenario == 'shell_restored':
    # the shell left at exit opens where another interface would, and only on a terminal
    r, exe = root()
    drive(exe, ['-s'], SHELL)
    expect_saved(r, 'Shell')
    drive(exe, [], SHELL, display=fltk)
    if fltk and not window(exe):
        problems.append('with no terminal, the saved shell kept the window from opening')

elif scenario == 'switch_saved':
    # the interface switched to is the one saved, and an option wins over what was saved
    r, exe = root()
    drive(exe, ['--tui-only'], ['wait:Completion \\(', 'key:F2'] + SHELL)
    expect_saved(r, 'Shell')
    drive(exe, ['--tui-only'], TERMINAL_WINDOWS)
    expect_saved(r, 'Words')

elif scenario == 'words_restored':
    r, exe = root()
    drive(exe, ['--tui-only'], TERMINAL_WINDOWS)
    drive(exe, [], TERMINAL_WINDOWS, display=True)

elif scenario == 'books_saved':
    # closing the window saves it; where no display answers, the start rule opens another
    r, exe = root()
    if not window(exe):
        problems.append('the window never showed')
    expect_saved(r, 'Books')
    steps, name = start_rule()
    drive(exe, [], steps)
    expect_saved(r, name)

elif scenario == 'window_first':
    # with a terminal and a display and nothing saved, the window opens ahead of the terminal windows
    r, exe = root()
    drive(exe, [], ["sh:'" + x_keys + "' 'dig deeper' close"], display=True)
    expect_saved(r, 'Books')

elif scenario == 'batch_saves_nothing':
    r, exe = root()
    batch(exe, ['-n', '-c', ':len'], '')
    batch(exe, ['-n'], ':len\n')
    expect_none(r)

elif scenario == 'outside_bin':
    # a program in no bin folder has no root, so no settings
    r, exe = root('program')
    drive(exe, ['-s'], SHELL)
    expect_none(r)

elif scenario == 'unreadable_settings':
    # a value that names no interface, or a file that isn't matchable text, leaves the start rule
    r, exe = root()
    steps, name = start_rule()
    for text in ['# matchable text 1\nmatchable Setting\n  property std::string value\n'
                 'cur_interface  value="Nowhere"\n', 'not matchable text\n']:
        open(os.path.join(r, 'settings'), 'w').write(text)
        drive(exe, [], steps)
        expect_saved(r, name)

else:
    problems.append('no scenario ' + scenario)

for p in problems:
    print(p)
print(str(len(problems)) + ' problems')
sys.exit(1 if problems else 0)
