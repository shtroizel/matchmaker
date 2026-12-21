# the root, the one folder a build installs into: which root a run builds into, and why

import os


REPOSITORY = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
USER_ROOT = 'shtroizel'
WORKTREE_ROOTS = 'shtroizel-development'



# the lines of a usage text that say what --root is, for each script that takes it
def usage():
    print('    --root=<folder>               the root to build into')
    print('                                    * default: ~/' + USER_ROOT)
    print('                                    * default in a linked git worktree:')
    print('                                      ~/' + WORKTREE_ROOTS + '/<the worktree\'s folder name>')
    print('                                    * the default of this checkout:')
    print('                                      ' + find(None)[0])
    print('                                    * a build\'s first line says which root and why')
    print('                                    * relative paths are relative to the current directory')



# a linked worktree's .git is a file that names its git directory, and that directory holds a commondir. A
# main worktree's .git is a folder, a submodule's git directory holds no commondir, and a release has no
# .git
def linked_worktree(tree):
    try:
        with open(os.path.join(tree, '.git')) as dot_git:
            words = dot_git.read().split(None, 1)
    except OSError:
        return False
    if len(words) != 2 or words[0] != 'gitdir:':
        return False
    return os.path.isfile(os.path.join(tree, words[1].strip(), 'commondir'))



# the root a build goes into, and why: the one --root names, else the default of the tree the scripts lie in
def find(named):
    if named is not None:
        return os.path.abspath(named), 'named by --root'
    home = os.path.expanduser('~')
    if linked_worktree(REPOSITORY):
        name = os.path.basename(REPOSITORY)
        return os.path.join(home, WORKTREE_ROOTS, name), 'the default root of the linked worktree ' + name
    return os.path.join(home, USER_ROOT), 'the default root'



# makes the root when it isn't there, and says whether a build can write into it
def can_write(root):
    try:
        os.makedirs(root, exist_ok=True)
    except OSError:
        return False
    return os.access(root, os.W_OK | os.X_OK)



# a build's first line, which says the root it goes into and why; the root, made when it wasn't there, or
# None when a build can't write into it
def start(named):
    root, why = find(named)
    print('building into ' + root + ': ' + why, flush=True)
    if not can_write(root):
        print('the root can\'t be written; --root=<folder> names another')
        return None
    return root
