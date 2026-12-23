#!/usr/bin/env python3
# fill_check.py <program> <work dir> <scenario> [<list>]
# Checks a fill. A copy of the program lies in a root of its own, <work dir>/root, and is given
# --fill=<folder>: an origin made here, which holds data in folders, a file of every byte value, an empty
# file, a name with a space, two lists in its folder lists, and names that begin with a dot.
#   whole            <root>/data holds each file of the origin byte for byte, the lists in data/lists, and
#                    nothing else: no name that begins with a dot
#   again            a second fill writes no file
#   changed          a file of the origin with other bytes of the same length, one that grew and one that
#                    is new reach the root, and no other file is written
#   own_kept         what the root holds and the origin doesn't stays: a file at the top, one in a folder
#                    of the origin's, and a list
#   list_kept        a list the root has stays as the root has it when the origin's differs, and the
#                    program names it; a list the root doesn't have comes in
#   last_one         of two --fill the later one is the origin
#   refuses_missing  an origin that isn't there: the program says so and makes no data
#   refuses_file     an origin that is a file: the same
#   no_root          a program that lies in no root's bin says so and writes nothing
#   bake_needs_data  a bake in a root with no data says so, names --fill and builds nothing
#   then_bakes       --fill with --bake=q fills first, from an origin whose list q is <list>, and the
#                    bake goes on (it is stopped where it starts to build matchable,
#                    build_and_install_run.py): its build directory, <root>/bases/q/build, keeps that
#                    list
#   no_list          --bake names a list the root's data doesn't hold: the program says so, names the
#                    lists that are there and makes no folder for the base
#   kept_list        --bake=q -r goes on with the list the build directory keeps: with the list of the
#                    root's data the same, the program says nothing of it; with another, it names the
#                    root's and says that it differs, and the build directory keeps its own (the bake
#                    is stopped where it starts to build matchable)

import os
import shutil
import subprocess
import sys

import build_and_install_run

program, work, scenario = sys.argv[1:4]
given_list = sys.argv[4] if len(sys.argv) > 4 else None
shutil.rmtree(work, ignore_errors=True)
os.makedirs(work)
program = build_and_install_run.in_own_root(program, work)
root = os.path.join(work, 'root')
data = os.path.join(root, 'data')
origin = os.path.join(work, 'origin')
failures = []

FILES = {
    '3201/3201.zip': bytes(range(256)) * 40,
    '3201/files.zip': b'',
    'Crumbs/text/2020/a post': b'the text of a post\n',
    'shtroizel': b'# matchable text 1\nattribute dataset shtroizel\n',
    'lists/all': b'# matchable text 1\nattribute list all\n',
    'lists/q': b'# matchable text 1\nattribute list q\n',
}
DOTTED = {'.git/config': b'[core]\n', 'Crumbs/.hidden': b'hidden\n', '.lock': b''}


def write(folder, files):
    for name, content in files.items():
        path = os.path.join(folder, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(content)


def fill(*origins, at=None):
    done = subprocess.run([at or program] + ['--fill=' + o for o in origins], stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, timeout=60)
    said = done.stdout.decode('latin-1')
    sys.stderr.write(said)
    return said, done.returncode


# each file under a folder by its name from there: its bytes, and what tells whether it was written
def state(folder):
    found = {}
    for at, _, names in os.walk(folder):
        for name in names:
            path = os.path.join(at, name)
            with open(path, 'rb') as f:
                content = f.read()
            status = os.stat(path)
            found[os.path.relpath(path, folder)] = (content, (status.st_ino, status.st_mtime_ns))
    return found


def holds(expected, what):
    found = state(data)
    for name in sorted(set(expected) | set(found)):
        if name not in found:
            failures.append('%s: the root has no %s' % (what, name))
        elif name not in expected:
            failures.append('%s: the root has %s, which it was not to get' % (what, name))
        elif found[name][0] != expected[name]:
            failures.append('%s: %s does not hold the bytes it was to' % (what, name))
    return found


def filled(said, status, written, what):
    if status != 0:
        failures.append('%s: the exit status is %d' % (what, status))
    count = '%d file%s written' % (written, '' if written == 1 else 's')
    if count not in said:
        failures.append('%s: the program does not say "%s"' % (what, count))


def untouched(before, after, but, what):
    for name in sorted(set(before) - set(but)):
        if name in after and before[name][1] != after[name][1]:
            failures.append('%s: %s was written again' % (what, name))


def whole():
    write(origin, DOTTED)
    said, status = fill(origin)
    filled(said, status, len(FILES), 'a first fill')
    holds(FILES, 'a first fill')
    for folder, folders, names in os.walk(data):
        for name in folders + names:
            if name.startswith('.'):
                failures.append('the root got a name that begins with a dot: ' + os.path.join(folder, name))


def again():
    fill(origin)
    before = state(data)
    said, status = fill(origin)
    filled(said, status, 0, 'a second fill')
    untouched(before, holds(FILES, 'a second fill'), [], 'a second fill')


def changed():
    fill(origin)
    before = state(data)
    new = dict(FILES)
    new['shtroizel'] = FILES['shtroizel'].replace(b'shtroizel', b'shtroizle')
    new['3201/3201.zip'] = FILES['3201/3201.zip'] + b'more'
    new['Crumbs/text/2021/new'] = b'a new post\n'
    write(origin, new)
    said, status = fill(origin)
    filled(said, status, 3, 'a fill after three changes')
    untouched(before, holds(new, 'a fill after three changes'),
              ['shtroizel', '3201/3201.zip', 'Crumbs/text/2021/new'], 'a fill after three changes')


def own_kept():
    fill(origin)
    own = {'my-fork': b'a fork of my own\n', 'Crumbs/notes': b'notes\n', 'lists/mine': b'my list\n'}
    write(data, own)
    said, status = fill(origin)
    filled(said, status, 0, 'a fill over files of the root')
    holds({**FILES, **own}, 'a fill over files of the root')


def list_kept():
    fill(origin)
    own = {'lists/q': b'# matchable text 1\nattribute list q\n# as a person wrote it\n'}
    write(data, own)
    new = {'lists/q': b'# matchable text 1\nattribute list q\n# as the project has it now\n',
           'lists/new': b'# matchable text 1\nattribute list new\n'}
    write(origin, new)
    said, status = fill(origin)
    filled(said, status, 1, 'a fill over a list of the root')
    holds({**FILES, **new, **own}, 'a fill over a list of the root')
    kept = os.path.join(data, 'lists', 'q')
    if not any(kept in line for line in said.splitlines()):
        failures.append('the program does not name the list the root keeps: ' + kept)


def last_one():
    other = os.path.join(work, 'other')
    write(other, {'another': b'of the other origin\n'})
    said, status = fill(origin, other)
    filled(said, status, 1, 'two origins')
    holds({'another': b'of the other origin\n'}, 'two origins')


def refused(said, status, word, what):
    if status == 0:
        failures.append('%s: the exit status is 0' % what)
    if word not in said:
        failures.append('%s: the program does not say %s' % (what, word))
    if os.path.exists(data):
        failures.append('%s: the root got a data folder' % what)


def refuses_missing():
    nowhere = os.path.join(work, 'nowhere')
    said, status = fill(nowhere)
    refused(said, status, 'no folder at ' + nowhere, 'an origin that is not there')


def refuses_file():
    file = os.path.join(origin, 'shtroizel')
    said, status = fill(file)
    refused(said, status, 'no folder at ' + file, 'an origin that is a file')


def no_root():
    loose = shutil.copy2(program, os.path.join(work, 'matchmaker'))
    before = build_and_install_run.listing(work)
    said, status = fill(origin, at=loose)
    refused(said, status, 'lies in no root', 'a program in no root')
    for path in sorted(set(before) ^ set(build_and_install_run.listing(work))):
        failures.append('a program in no root made or removed ' + path)


def bake(options, name='q'):
    return build_and_install_run.run_program(program, ['--bake=' + name] + options)


def bake_needs_data():
    before = build_and_install_run.listing(work)
    said, went_on, status = bake([])
    refused('\n'.join(said), status, '--fill=<folder> fills it', 'a bake in a root with no data')
    if went_on:
        failures.append('the bake went on')
    if not any(data in line for line in said):
        failures.append('the program does not name ' + data)
    for path in sorted(set(before) ^ set(build_and_install_run.listing(work))):
        failures.append('a bake in a root with no data made or removed ' + path)


def then_bakes():
    with open(given_list, 'rb') as f:
        files = dict(FILES, **{'lists/q': f.read()})
    write(origin, files)
    said, went_on, status = bake(['--fill=' + origin])
    if not went_on:
        failures.append('the bake did not go on to build matchable')
    holds(files, 'a fill with a bake')
    kept = os.path.join(root, 'bases', 'q', 'build', 'list')
    if not os.path.isfile(kept):
        failures.append('the build directory keeps no list: no file ' + kept)
    else:
        with open(kept, 'rb') as f:
            if f.read() != files['lists/q']:
                failures.append(kept + ' is not the list the fill brought')


def no_list():
    fill(origin)
    said, went_on, status = bake([], name='quick')
    if status == 0:
        failures.append('a bake of a list the root does not hold: the exit status is 0')
    if not any('no list quick' in line for line in said):
        failures.append('the program does not say: no list quick')
    if went_on:
        failures.append('the bake went on')
    if not any(os.path.join(data, 'lists') in line and 'all, q' in line for line in said):
        failures.append('the program does not name the lists of ' + os.path.join(data, 'lists'))
    if os.path.exists(os.path.join(root, 'bases')):
        failures.append('the program made ' + os.path.join(root, 'bases'))


def kept_list():
    fill(origin)
    kept = os.path.join(root, 'bases', 'q', 'build', 'list')
    os.makedirs(os.path.dirname(kept))
    other = b'# matchable text 1\nattribute list q\n\n'
    for content, differs in ((FILES['lists/q'], False), (other, True)):
        with open(kept, 'wb') as f:
            f.write(content)
        said, went_on, status = bake(['-r'])
        if not went_on:
            failures.append('the bake did not go on to build matchable')
        told = any(os.path.join(data, 'lists', 'q') in line and 'differs from the list this build keeps'
                   in line for line in said)
        if told != differs:
            failures.append('with a list that %s the kept one, the program %s'
                            % ('differs from' if differs else 'is', 'says nothing of it' if differs
                               else 'says that it differs'))
        with open(kept, 'rb') as f:
            if f.read() != content:
                failures.append('the build directory no longer keeps its list')


write(origin, FILES)
{
    'whole': whole, 'again': again, 'changed': changed, 'own_kept': own_kept, 'list_kept': list_kept,
    'last_one': last_one, 'refuses_missing': refuses_missing, 'refuses_file': refuses_file,
    'no_root': no_root, 'bake_needs_data': bake_needs_data, 'then_bakes': then_bakes,
    'no_list': no_list, 'kept_list': kept_list,
}[scenario]()
for failure in failures:
    print(failure)
print('%s: %d problems' % (scenario, len(failures)))
sys.exit(1 if failures else 0)
