#!/usr/bin/env python3
# mini_stopped_check.py <build_and_install.py> <base's folder> <work dir> <scenario> <option>...
# Runs build_and_install.py with the options given (those of the base's build, --bake=<list> among them,
# without -r, -f and --time-compiles) and checks what a stopped run costs the next one. A run is stopped
# by killing it with everything it started when the data reader ends its first task, so the workspace is
# half written. Each run that ends times its compiles into a log of its own in <work dir>; the sources of
# the library are those of the build's workspace and of matchmaker's src, which the program wrote into
# the build directory's folder source. The build directory is <base's folder>/build.
#   rerun   on a finished build: -r compiles nothing. -r -f is stopped, and -r -f again compiles no
#           source of the library; -r -f is stopped again, and -r alone says that the workspace is as
#           it was and compiles nothing. A folder workspace_discard, which a run leaves when it is
#           stopped while it removes the earlier workspace, is gone after the next run. After each of
#           these runs that ends, the build directory holds its workspace and no other folder of a
#           workspace, and every file of the workspace has the size and the time it had at the start,
#           since the data is the same throughout. Then the leaf table is edited: -r writes it again
#           from the leaf list and compiles it alone. Last, an object of the data reader is removed: -f,
#           which goes on with the build without -r, compiles that one source of the reader again.
#           Each run that ends installs into the slot the file newest didn't name and names it there,
#           and leaves the slot that was newest as it was; a run that is stopped leaves newest, and
#           the slot it names, as they were (slots.py)
#   fresh   with no <base's folder>: a build that starts fresh is stopped, which leaves no file newest
#           and no slot, and -r runs the data reader again (it is stopped there too)

import os
import shutil
import signal
import subprocess
import sys

import slots

script, base, work, scenario = sys.argv[1:5]
options = sys.argv[5:]
build = os.path.join(base.rstrip('/'), 'build')
workspace = os.path.join(build, 'workspace')
root = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
src = os.path.join(build, 'source', 'matchmaker', 'src') + os.sep
failures = []
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
if scenario == 'fresh':
    shutil.rmtree(base, ignore_errors=True)


def command(name, more):
    return [sys.executable, '-u', script] + options + ['--time-compiles=' + os.path.join(work, name)] + more


def log_of(name):
    return os.path.join(work, name + '.log')


# runs to the end; the sources it compiled
def finished(name, more):
    with open(log_of(name), 'wb') as log:
        code = subprocess.run(command(name, more), stdout=log, stderr=subprocess.STDOUT).returncode
    if code != 0:
        failures.append('%s exited with %d, see %s' % (' '.join(more), code, log_of(name)))
    if not os.path.exists(os.path.join(work, name)):
        return []
    with open(os.path.join(work, name)) as f:
        return [line.split(' ', 2)[2] for line in f.read().splitlines()]


# kills the run when the data reader ends its first task; otherwise is the failure to report
def stopped(name, more, otherwise):
    run = subprocess.Popen(command(name, more), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                           start_new_session=True)
    reached = False
    with open(log_of(name), 'wb') as log:
        for line in run.stdout:
            log.write(line)
            if b'------>' in line or b'matchables are ready!' in line:
                reached = b'------>' in line
                os.killpg(run.pid, signal.SIGKILL)
                break
        log.write(run.stdout.read())
    run.wait()
    if not reached:
        failures.append('%s, see %s' % (otherwise, log_of(name)))
    return reached


def of_library(sources):
    return [s for s in sources if s.startswith(workspace + os.sep) or s.startswith(src)]


def expect_none(run, sources):
    if sources:
        failures.append('%s compiled %d sources, the first %s' % (run, len(sources), sources[0]))


def workspace_state():
    state = {}
    for folder, _, names in os.walk(workspace):
        for name in names:
            path = os.path.join(folder, name)
            state[os.path.relpath(path, workspace)] = (os.stat(path).st_size, os.stat(path).st_mtime_ns)
    return state


def expect_workspace(run, state):
    folders = sorted(n for n in os.listdir(build) if n.startswith('workspace'))
    if folders != ['workspace']:
        failures.append('after %s the build directory holds %s' % (run, ', '.join(folders)))
    now = workspace_state()
    differing = sorted(p for p in set(state) | set(now) if state.get(p) != now.get(p))
    if differing:
        failures.append('after %s %d files of the workspace are gone, new or of another size or time, the '
                        'first %s' % (run, len(differing), differing[0]))


slot = {'newest': slots.newest(base)}
slot['held'] = slots.state(base, slot['newest']) if slot['newest'] else {}


# a run that ended installed into the other slot, named it in newest and left the one before as it was
def expect_other_slot(run):
    was, now = slot['newest'], slots.newest(base)
    if now != slots.other(was):
        failures.append('after %s newest names %s, and it named %s before' % (run, now, was))
    failures.extend(slots.changes(run, base, was, slot['held']))
    slot['newest'], slot['held'] = now, slots.state(base, now)


# a run that was stopped left newest, and the slot it names, as they were
def expect_same_slot(run):
    if slots.newest(base) != slot['newest']:
        failures.append('after %s newest names %s, and it named %s before'
                        % (run, slots.newest(base), slot['newest']))
    failures.extend(slots.changes(run, base, slot['newest'], slot['held']))


if scenario == 'rerun':
    state = workspace_state()
    expect_none('-r on a finished build', finished('resumed', ['-r']))
    expect_workspace('-r on a finished build', state)
    expect_other_slot('-r on a finished build')
    if stopped('stopped_1', ['-r', '-f'], '-r -f was not stopped while the data reader ran'):
        expect_same_slot('a stopped -r -f')
        expect_none('-r -f after a stopped -r -f', of_library(finished('again_1', ['-r', '-f'])))
        expect_workspace('-r -f after a stopped -r -f', state)
        expect_other_slot('-r -f after a stopped -r -f')
    if stopped('stopped_2', ['-r', '-f'], '-r -f was not stopped while the data reader ran'):
        expect_same_slot('a second stopped -r -f')
        os.makedirs(os.path.join(build, 'workspace_discard', 'datasets'))
        expect_none('-r after a stopped -r -f', finished('again_2', ['-r']))
        expect_workspace('-r after a stopped -r -f', state)
        expect_other_slot('-r after a stopped -r -f')
        with open(log_of('again_2'), 'rb') as f:
            if b'the workspace is as it was before that' not in f.read():
                failures.append('-r after a stopped -r -f does not say that the workspace is as it was')
    table = os.path.join(workspace, 'generated_src', 'tree_data.cpp')
    with open(table, 'a') as f:
        f.write('// edited\n')
    compiled = finished('table', ['-r'])
    with open(table) as f:
        if '// edited' in f.read():
            failures.append('-r left an edited leaf table as it was')
    if compiled != [table]:
        failures.append('-r after an edit of the leaf table compiled %d sources: %s'
                        % (len(compiled), ', '.join(compiled[:3])))
    reader_objects = os.path.join(build, 'data_reader_build', 'CMakeFiles', 'data_reader.dir', 'src')
    os.remove(os.path.join(reader_objects, 'terms.cpp.o'))
    compiled = finished('reader', ['-f'])
    if len(compiled) != 1 or not compiled[0].endswith('/data_reader/src/terms.cpp'):
        failures.append('-f after an object of the data reader was removed compiled %d sources: %s'
                        % (len(compiled), ', '.join(compiled[:3])))
elif scenario == 'fresh':
    if stopped('stopped', [], 'the fresh build was not stopped while the data reader ran'):
        left = sorted(name for name in ('newest', 'A', 'B') if os.path.exists(os.path.join(base, name)))
        if left:
            failures.append('a fresh build that was stopped left ' + ', '.join(left))
        stopped('again', ['-r'], '-r after a stopped fresh build did not run the data reader')
else:
    failures.append('unknown scenario ' + scenario)

for failure in failures:
    print(failure)
print('%s: %d problems' % (scenario, len(failures)))
sys.exit(1 if failures else 0)
