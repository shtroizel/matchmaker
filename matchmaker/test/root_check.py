#!/usr/bin/env python3
# root_check.py <build_and_install.py> <work dir> <scenario>
# Checks which root build_and_install.py builds into, by its first line. A copy of the script lies in a
# tree made for the scenario under <work dir>, and the home folder is <work dir>/home:
#   main        the main worktree of a git repository: <home>/shtroizel
#   release     a tree with no .git: <home>/shtroizel
#   submodule   a tree whose .git is a file naming a git directory that holds no commondir: <home>/shtroizel
#   linked      a linked worktree in the folder wt-of-a-branch:
#               <home>/shtroizel-development/wt-of-a-branch
#   named       the linked worktree again with --root=<folder>: that folder, and no default root is made
#   relative    --root with a relative path: read from the current directory
#   empty       --root= with no folder: the script stops before it names a root
#   locked      --root in a folder that can't be written: the script says so and builds nothing
#   read_only   --root is a folder that is there and can't be written: the same
#   file        --root is a file: the same
#   toolchain   --root is a folder whose toolchain is a link to a folder that says it is whole, and the
#               run takes the pinned toolchain: the script says that it builds with the toolchain in
#               <root>/toolchain, under the name build_toolchain.py -p prints, and builds none
# In the first six and the last the script has to make the root and go on to build the program, where it
# is stopped (build_and_install_run.py). The scenarios with a linked worktree need git, those with a
# folder that can't be written a user who isn't root, and the last cmake 3.21: without it the check ends
# with 77.

import os
import shutil
import stat
import subprocess
import sys

import build_and_install_run

script, work, scenario = sys.argv[1:4]
for folder, _, _ in os.walk(work):
    os.chmod(folder, stat.S_IRWXU)
shutil.rmtree(work, ignore_errors=True)
home = os.path.join(work, 'home')
trees = os.path.join(work, 'trees')
os.makedirs(home)
os.makedirs(trees)
env = dict(os.environ, HOME=home)


def git(tree, *words):
    command = ['git', '-C', tree, '-c', 'user.name=root_check', '-c', 'user.email=root_check@localhost',
               '-c', 'commit.gpgsign=false'] + list(words)
    return subprocess.run(command, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)


# a tree that holds the scripts where a repository does
def tree(name):
    path = os.path.join(trees, name)
    shutil.copytree(os.path.dirname(os.path.realpath(script)), os.path.join(path, 'scripts'),
                    ignore=shutil.ignore_patterns('__pycache__'))
    return path


def main_worktree():
    path = tree('main')
    for words in (['init', '-q'], ['add', 'scripts'], ['commit', '-q', '-m', 'the scripts']):
        done = git(path, *words)
        if done.returncode != 0:
            print(done.stdout.decode('latin-1'))
            sys.exit('git ' + words[0] + ' failed')
    return path


def linked_worktree():
    path = os.path.join(trees, 'wt-of-a-branch')
    done = git(main_worktree(), 'worktree', 'add', '-q', path)
    if done.returncode != 0:
        print(done.stdout.decode('latin-1'))
        sys.exit('git worktree add failed')
    return path


needs_git = scenario in ('main', 'linked', 'named')
if needs_git and shutil.which('git') is None:
    print('no git to make a worktree with')
    sys.exit(77)
if scenario in ('locked', 'read_only') and os.geteuid() == 0:
    print('root writes where it likes')
    sys.exit(77)

user_root = os.path.join(home, 'shtroizel')
options = []
cwd = None
builds = True
pinned = False
toolchain = None
expected_why = 'the default root'
if scenario == 'main':
    source, root = main_worktree(), user_root
elif scenario == 'release':
    source, root = tree('release'), user_root
elif scenario == 'submodule':
    source, root = tree('submodule'), user_root
    os.makedirs(os.path.join(trees, 'modules', 'submodule'))
    with open(os.path.join(source, '.git'), 'w') as dot_git:
        dot_git.write('gitdir: ../modules/submodule\n')
elif scenario == 'linked':
    source = linked_worktree()
    root = os.path.join(home, 'shtroizel-development', 'wt-of-a-branch')
    expected_why = 'the default root of the linked worktree wt-of-a-branch'
elif scenario == 'named':
    source, root = linked_worktree(), os.path.join(work, 'named', 'root')
    options = ['--root=' + root]
    expected_why = 'named by --root'
elif scenario == 'relative':
    source, root = tree('release'), os.path.join(work, 'from_here', 'root')
    options, cwd = ['--root=from_here/root'], work
    expected_why = 'named by --root'
elif scenario == 'empty':
    source, root, builds = tree('release'), None, False
    options = ['--root=']
elif scenario == 'locked':
    source, root, builds = tree('release'), os.path.join(work, 'locked', 'root'), False
    os.makedirs(os.path.dirname(root))
    os.chmod(os.path.dirname(root), stat.S_IRUSR | stat.S_IXUSR)
    options = ['--root=' + root]
elif scenario == 'read_only':
    source, root, builds = tree('release'), os.path.join(work, 'read_only'), False
    os.makedirs(root)
    os.chmod(root, stat.S_IRUSR | stat.S_IXUSR)
    options = ['--root=' + root]
elif scenario == 'file':
    source, root, builds = tree('release'), os.path.join(work, 'file'), False
    with open(root, 'w') as f:
        f.write('no folder\n')
    options = ['--root=' + root]
elif scenario == 'toolchain':
    source, root, pinned = tree('release'), os.path.join(work, 'named', 'root'), True
    options = ['--root=' + root]
    expected_why = 'named by --root'
    printed = subprocess.run(
        [sys.executable, os.path.join(source, 'scripts', 'build_toolchain.py'), '-p'] + options,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT).stdout.decode('latin-1').strip()
    toolchain = os.path.join(root, 'toolchain', os.path.basename(printed))
    whole = os.path.join(work, 'whole')
    os.makedirs(whole)
    with open(os.path.join(whole, 'matchmaker_toolchain_complete'), 'w') as f:
        f.write('a toolchain for root_check.py\n')
    os.makedirs(os.path.dirname(toolchain))
    os.symlink(whole, toolchain)
else:
    sys.exit('no scenario ' + scenario)

said, went_on, status = build_and_install_run.run(
    os.path.join(source, 'scripts', os.path.basename(script)), options, cwd=cwd, env=env, pinned=pinned)
if any('needs cmake 3.21' in line for line in said):
    print('the pinned toolchain needs a newer cmake')
    sys.exit(77)

failures = []
if scenario == 'empty':
    if said[:1] != ['--root must name a folder']:
        failures.append('the first line is not: --root must name a folder')
    if went_on or status == 0:
        failures.append('the script did not stop')
else:
    first = 'building into ' + root + ': ' + ('named by --root' if not builds else expected_why)
    if said[:1] != [first]:
        failures.append('the first line is not: ' + first)
if toolchain is not None:
    if printed != toolchain:
        failures.append('build_toolchain.py -p prints ' + printed + ', not ' + toolchain)
    if 'building with the pinned toolchain in ' + toolchain not in said:
        failures.append('the script does not say: building with the pinned toolchain in ' + toolchain)
    if sorted(os.listdir(os.path.dirname(toolchain))) != [os.path.basename(toolchain)]:
        failures.append('the script wrote beside the toolchain: ' +
                        str(sorted(os.listdir(os.path.dirname(toolchain)))))
if builds:
    if not went_on:
        failures.append('the script did not go on to build the program')
    if not os.path.isdir(root):
        failures.append('the root is not made: ' + root)
elif scenario != 'empty':
    if went_on:
        failures.append('the script went on to build')
    elif status == 0:
        failures.append('the script ended with the exit status 0')
    if not any("the root can't be written" in line for line in said):
        failures.append("the script does not say that the root can't be written")
    if scenario == 'locked' and os.path.exists(root):
        failures.append('the root is made: ' + root)
made = sorted(os.listdir(home))
expected_made = [os.path.relpath(root, home).split(os.sep)[0]] if root and root.startswith(home) else []
if made != expected_made:
    failures.append('the home folder holds ' + str(made) + ', not ' + str(expected_made))

for failure in failures:
    print(failure)
print('%d lines from the script' % len(said))
sys.exit(1 if failures else 0)
