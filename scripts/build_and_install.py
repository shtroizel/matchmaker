#!/usr/bin/env python3

import filecmp
import os
import multiprocessing
import shutil
import subprocess
import sys
import getopt

from concurrent.futures import ThreadPoolExecutor
from shutil import which

import build_toolchain


def usage():
    print('build_and_install.py builds the program into a root, the one folder a build installs into, and')
    print('then a library when it is asked for one, in one of three ways:\n')
    print('    build_and_install.py [option]...')
    print('        the program alone, <root>/bin/matchmaker')
    print('    build_and_install.py --base=<file> [option]...')
    print('        from nothing: removes the build directory and builds everything the base lists')
    print('    build_and_install.py -r [option]...')
    print('        incremental: goes on with the build directory and compiles what is out of date')
    print('    build_and_install.py -f [option]...')
    print('        incremental, and reads the data again: the data reader runs, and what it wrote anew is')
    print('        compiled\n')
    print('options for building matchmaker:\n')
    print('    -h, --help                    print this message\n')
    print('    --root=<folder>               the root to build into')
    print('                                    * default: ~/' + USER_ROOT)
    print('                                    * default in a linked git worktree:')
    print('                                      ~/' + WORKTREE_ROOTS + '/<the worktree\'s folder name>')
    print('                                    * the default of this checkout:')
    print('                                      ' + find_root(None)[0])
    print('                                    * a build\'s first line says which root and why')
    print('                                    * the program is built in <root>/build and installed as')
    print('                                      <root>/bin/matchmaker')
    print('                                    * relative paths are relative to the current directory\n')
    print('    -D<name>=<value>              handed to the program\'s cmake as given (repeat to give')
    print('                                  several)')
    print('                                    * -Dncurses=OFF builds without the terminal windows')
    print('                                    * -Dfltk=OFF builds without the window')
    print('                                    * -Ddiggable_images=<folder> installs the pictures')
    print('                                    * <root>/build keeps each one until it is given again\n')
    print('    -b  --build_dir               the library\'s build directory')
    print('                                    * default is <repository>/matchmaker/build')
    print('                                    * relative paths are relative to <repository>/matchmaker\n')
    print('    -i  --install_dir             the library\'s install directory')
    print('                                    * default is <repository>/matchmaker/install')
    print('                                    * relative paths are relative to <build_dir>\n')
    print('    --toolchain=<dir>             the LLVM install holding the pinned toolchain')
    print('                                    * default: build_toolchain.py\'s, built first when it')
    print('                                      isn\'t there yet (once per user, about 7 CPU hours)')
    print('                                    * its clang, lld and libc++ build the program, matchable,')
    print('                                      the data reader and the libraries')
    print('                                    * libc++ is linked into each library, so the install loads')
    print('                                      into programs built with any compiler')
    print('                                    * the tests build with the system compiler\n')
    print('    -S, --system_compiler         build with the system compiler in place of the toolchain')
    print('                                    * cmake\'s choice, which CC and CXX in the environment set')
    print('                                    * links with gold when installed, unless --linker\n')
    print('    -r, --incremental             go on with the build directory as it stands')
    print('                                    * compiles what is out of date and links what that changes')
    print('                                    * the data stays as it was read, and -f reads it again')
    print('                                    * the leaf table is written again when it is out of date')
    print('                                    * builds the base the build directory keeps')
    print('                                    * a build directory that keeps no base, or that was made')
    print('                                      in two stages (it has a second directory')
    print('                                      <build_dir>_stage_0), is built from nothing: --base in')
    print('                                      place of -r\n')
    print('    -f, --fresh_data              incremental, and read the data again')
    print('                                    * implies -r')
    print('                                    * the importers and the data reader run again, the reader')
    print('                                      built first from what changed in its sources, and the')
    print('                                      workspace is written anew')
    print('                                    * a file that holds what it held keeps its time, so only')
    print('                                      what changed is compiled again')
    print('                                    * the earlier workspace is kept until the new one is whole:')
    print('                                      after a run that ended before that, the next run goes on')
    print('                                      from the earlier workspace\n')
    print('    -j  --jobs                    max jobs')
    print('                                    * default is cpu count [' +                                 \
            str(multiprocessing.cpu_count()) + ']\n')
    print('    --base=<file>                 the base to build: the file that lists the datasets and the')
    print('                                  books a library is built from')
    print('                                    * a library from nothing needs it; the build directory')
    print('                                      keeps its base, which -r and -f go on with, and the base')
    print('                                      is installed beside the library')
    print('                                    * relative paths are relative to the current directory')
    print('                                    * matchmaker/data_reader/bases holds the ones that come')
    print('                                      with matchmaker: ' +
          ', '.join(sorted(os.listdir(BASES_DIR))))
    print('                                    * q, the Crumbs book annotated by the dictionaries, builds')
    print('                                      much faster than all, every dataset and the book')
    print('                                    * every build installs under the same names, so give')
    print('                                      each base its own -b and -i\n')
    print('    -d, --debug                   debug build, of the program and of the library\n')
    print('    -e, --export                  export every symbol, for loading units of words at run time')
    print('                                    * units are compiled with MATCHABLE_UNLOADABLE against the')
    print('                                      type header installed per leaf in leaf_types/')
    print('                                    * programs start slower and the link needs more memory\n')
    print('    -s, --skip_tests              skip the tests run before the data reader')
    print('                                    * tests are in <repository>/matchmaker/test, built in')
    print('                                      Release')
    print('                                    * every label but mini_build, which is a whole build\n')
    print('    --data_dir=<dir>              data to build from in place of matchmaker/data_reader/data')
    print('                                    * the importers and the data reader read it')
    print('                                    * same layout as the unpacked matchmaker/data_reader/data')
    print('                                    * for building from small test data\n')
    print('    --linker=<linker>             linker for the matchmaker libraries')
    print('                                    * gold, lld, mold, or another name the compiler takes')
    print('                                      as -fuse-ld=<linker>')
    print('                                    * default: the compiler\'s own linker')
    print('                                    * without it, the toolchain\'s lld')
    print('                                    * with -S and without it, gold when installed\n')
    print('    --leaf_budget=<words>         the most words in a leaf (default 170)')
    print('                                    * leaves are cut by content (leaf_cuts.h)')
    print('                                    * smaller budgets give more, smaller leaves (mini builds)\n')
    print('    --array_budget=<ints>         the most ints in a compiled file of the generated arrays')
    print('                                    * default 1000000')
    print('                                    * the data reader cuts its arrays to fit, so each file')
    print('                                      compiles within bounded memory however many books')
    print('                                    * smaller budgets give more, smaller files (mini builds)\n')
    print('    --array_form=<form>           the form the generated arrays are compiled in')
    print('                                    * binary: the data reader writes their ints as binary')
    print('                                      files, which the assembler includes whole (default)')
    print('                                    * text: as C++ arrays of ints, readable in the build tree')
    print('                                    * binary is for ELF targets (Linux, Android); text builds')
    print('                                      for any target')
    print('                                    * takes effect when the data reader runs: a build from')
    print('                                      nothing, or -f\n')
    print('    --time_compiles=<file>        append "<seconds> <peak RSS KB> <source>" to file per compile')
    print('                                    * covers matchable, the data reader and the libraries')
    print('                                    * turning it on or off for a kept build (-r) compiles')
    print('                                      everything again; changing the file does not')
    print('                                    * Linux and macOS\n')



# Ninja limits how many leaf libraries link at once; a build directory keeps the generator it was made with
def generator_args(build_dir):
    if os.path.exists(os.path.join(build_dir, 'CMakeCache.txt')):
        return []
    if os.name == 'nt' or which('ninja') is not None:
        return ['-G', 'Ninja']
    return []



# A run that writes the workspace anew sets the earlier one aside as <build_dir>/workspace_before, or
# makes that folder empty when there was none, writes the new workspace in its place, where the files
# that name their own path are right, and takes the earlier one away once the new one is whole. So a
# run that was stopped in between left workspace_before, and the next run puts it back: the workspace
# is whole or it isn't there, and what was compiled from it is still current. workspace_discard is the
# earlier workspace on its way out
def workspace_before(build_dir):
    return build_dir + 'workspace_before'



def workspace_discard(build_dir):
    return build_dir + 'workspace_discard'



def take_back_workspace(build_dir):
    workspace = build_dir + 'workspace'
    shutil.rmtree(workspace_discard(build_dir), ignore_errors=True)
    if not os.path.exists(workspace_before(build_dir)):
        return
    print('the last run ended before its new workspace was whole: the workspace is as it was before that')
    print('run, and -f reads the data again\n')
    shutil.rmtree(workspace, ignore_errors=True)
    if os.listdir(workspace_before(build_dir)):
        os.rename(workspace_before(build_dir), workspace)
    else:
        os.rmdir(workspace_before(build_dir))



def set_workspace_aside(build_dir):
    workspace = build_dir + 'workspace'
    if os.path.exists(workspace):
        os.rename(workspace, workspace_before(build_dir))
    else:
        os.makedirs(workspace_before(build_dir))
    os.makedirs(workspace)



# gives each file of the new workspace that holds what it held in the earlier one its earlier modification
# time, so only the files whose content changed are compiled again, and takes the earlier workspace away
def finish_workspace(build_dir):
    workspace = build_dir + 'workspace'
    before = workspace_before(build_dir)

    def keep_time(path):
        new, old = os.path.join(workspace, path), os.path.join(before, path)
        if os.path.isfile(old) and filecmp.cmp(new, old, shallow=False):
            os.utime(new, ns=(os.stat(new).st_atime_ns, os.stat(old).st_mtime_ns))

    paths = [os.path.relpath(os.path.join(d, n), workspace) for d, _, names in os.walk(workspace)
             for n in names]
    with ThreadPoolExecutor() as pool:
        list(pool.map(keep_time, paths))
    os.rename(before, workspace_discard(build_dir))
    shutil.rmtree(workspace_discard(build_dir))



def copy_if_changed(source, destination):
    if not os.path.exists(destination) or not filecmp.cmp(source, destination, shallow=False):
        shutil.copy(source, destination)



# a retained build directory caches the compile launcher, so each configure sets it again (empty without
# --time_compiles); the log is named in MM_TIME_COMPILES, so a new log keeps the compile commands
def launcher_args():
    return ['-DCMAKE_CXX_COMPILER_LAUNCHER=' + os.environ.get('CMAKE_CXX_COMPILER_LAUNCHER', '')]



# cmake reads its toolchain file from the environment, so matchable's and the data reader's build scripts
# configure with the pinned toolchain too
def use_toolchain(toolchain):
    os.environ['MM_TOOLCHAIN'] = toolchain
    os.environ['CMAKE_TOOLCHAIN_FILE'] = MATCHMAKER_ROOT + 'workspace_common/pinned_toolchain.cmake'



def cmake_version():
    words = subprocess.run(['cmake', '--version'], stdout=subprocess.PIPE).stdout.decode().split()
    return tuple(int(n) for n in words[2].split('-')[0].split('.')[:2])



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



# the root a build goes into, and why: the one --root names, else the default of the tree the script lies in
def find_root(named):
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



# the value a build directory's cmake cache keeps under a name, or None when it keeps none
def cached(build_dir, name):
    try:
        with open(os.path.join(build_dir, 'CMakeCache.txt')) as cache:
            for line in cache:
                if line.startswith(name + ':'):
                    return line.split('=', 1)[1].rstrip('\n') or None
    except OSError:
        pass
    return None



# builds the program in <root>/build and installs it into the root, as <root>/bin/matchmaker. cmake is
# started where the script was, so a folder in a define is read from there. A build directory keeps the
# compiler it was made with, so one made with another compiler than this run's is removed first
def build_program(root, toolchain, jobs, debug, defines):
    print('\n\nbuild and install the program:\n\n', flush=True)
    build_dir = os.path.join(root, 'build')
    if os.path.exists(os.path.join(build_dir, 'CMakeCache.txt')) \
            and cached(build_dir, 'MM_TOOLCHAIN') != toolchain:
        print('the program was built with another compiler: removing ' + build_dir, flush=True)
        shutil.rmtree(build_dir)
    cmake_cmd = ['cmake', '-S', REPOSITORY + '/program', '-B', build_dir, '-DCMAKE_INSTALL_PREFIX=' + root,
                 '-DCMAKE_BUILD_TYPE=' + ('Debug' if debug else 'Release')]
    cmake_cmd += generator_args(build_dir)
    cmake_cmd += ['-D' + define for define in defines]
    for cmd in [cmake_cmd, ['cmake', '--build', build_dir, '-j', jobs], ['cmake', '--install', build_dir]]:
        if subprocess.run(cmd).returncode != 0:
            print('building the program failed')
            print('command was: ' + ' '.join(cmd))
            return False
    return True



def run_tests(matchmaker_root, test_build_dir, jobs):
    print('\n\nbuild and run the matchmaker tests:\n\n')
    env = {k: v for k, v in os.environ.items() if k != 'CMAKE_TOOLCHAIN_FILE'}
    cmake_cmd = ['cmake', '-S', matchmaker_root + 'test', '-B', test_build_dir,
                 '-DCMAKE_BUILD_TYPE=Release']
    cmake_cmd += generator_args(test_build_dir)
    for cmd in [cmake_cmd, ['cmake', '--build', test_build_dir, '-j' + jobs]]:
        if subprocess.run(cmd, env=env).returncode != 0:
            print('building the tests failed')
            return False
    ctest_cmd = ['ctest', '--output-on-failure', '-j' + jobs, '-LE', 'mini_build']
    if subprocess.run(ctest_cmd, cwd=test_build_dir, env=env).returncode != 0:
        print('\ntests failed (skip them with -s)')
        return False
    return True



REPOSITORY = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
MATCHMAKER_ROOT = REPOSITORY + '/matchmaker/'
BASES_DIR = MATCHMAKER_ROOT + 'data_reader/bases/'
USER_ROOT = 'shtroizel'
WORKTREE_ROOTS = 'shtroizel-development'



# says which bases come with matchmaker, each by the path of its file from the current directory
def print_bases():
    print('these come with matchmaker:')
    for name in sorted(os.listdir(BASES_DIR)):
        print('    ' + os.path.relpath(BASES_DIR + name))



# where a build directory keeps the base it is built from
def kept_base(build_dir):
    return build_dir + 'base'



# the build directory given, or the default, as an absolute path that ends with a /
def absolute_build_dir(build_dir):
    if build_dir == '':
        build_dir = MATCHMAKER_ROOT + 'build'
    if build_dir[0] != '/':
        build_dir = MATCHMAKER_ROOT + build_dir
    while build_dir[-1] == '/':
        build_dir = build_dir[:-1]
    return build_dir + '/'



# where a build made in two stages kept its first stage, beside the build directory
def two_stage_dir(build_dir):
    return build_dir[:-1] + '_stage_0'



def build_and_install(incremental, fresh_data, jobs,
                      build_dir, install_dir, debug, base, skip_tests,
                      data_dir, export, linker, leaf_budget, array_budget, array_form):

    start_dir = os.getcwd()

    matchmaker_root = MATCHMAKER_ROOT
    os.chdir(matchmaker_root)

    if install_dir == '':
        install_dir = matchmaker_root + 'install'
    while install_dir[-1] == '/':
        install_dir = install_dir[:-1]
    install_dir = install_dir + '/'
    abs_install_dir = install_dir
    if abs_install_dir[0] != '/':
        abs_install_dir = build_dir + install_dir

    matchable_build_dir = build_dir + 'matchable_build'
    data_reader_build_dir = build_dir + 'data_reader_build'
    data_reader_install_dir = build_dir + 'data_reader_install'

    try:
        if not incremental:
            with open(base, 'rb') as given:
                listed = given.read()
            if os.path.exists(build_dir):
                print('starting from nothing, removing ' + build_dir + '; -r goes on with it', flush=True)
            for earlier in [two_stage_dir(build_dir), build_dir]:
                if os.path.exists(earlier):
                    shutil.rmtree(earlier)
        if not os.path.exists(build_dir):
            os.makedirs(build_dir)
        if not incremental:
            with open(kept_base(build_dir), 'wb') as kept:
                kept.write(listed)
    except OSError as error:
        print("Failed to create matchmaker build directory '%s'" % os.path.abspath(build_dir))
        exit(1)

    try:
        if not os.path.exists(abs_install_dir):
            os.makedirs(abs_install_dir)
    except OSError as error:
        pass

    workspace_dir = build_dir + 'workspace/'
    leaf_list = workspace_dir + 'leaf_list'
    take_back_workspace(build_dir)
    workspace_exists = os.path.exists(workspace_dir)

    def copy_cmake_files():
        for name in ['CMakeLists.txt', 'config.cmake.in']:
            copy_if_changed(matchmaker_root + 'workspace_common/' + name, workspace_dir + name)

    # always update cmake files
    if workspace_exists:
        copy_cmake_files()

    # a build that doesn't continue an earlier one starts with the tests and matchable; the data reader,
    # which fills the workspace, runs for it too, and again whenever -f asks
    new_build = not incremental or not workspace_exists
    reader_runs = new_build or fresh_data
    if reader_runs:

        if new_build and not skip_tests:
            if not run_tests(matchmaker_root, build_dir + 'test_build', jobs):
                os.chdir(start_dir)
                exit(1)

        if new_build:

            # first build and install matchable, which is installed with matchmaker
            print('\n\nbuild and install matchable:\n\n')

            build_matchable_cmd = ['../matchable/scripts/build_and_install.py']
            build_matchable_cmd.append('-j' + jobs)
            build_matchable_cmd.append('-l')
            build_matchable_cmd.append('-b')
            build_matchable_cmd.append(matchable_build_dir)
            build_matchable_cmd.append('-i')
            build_matchable_cmd.append(abs_install_dir)
            if subprocess.run(build_matchable_cmd).returncode != 0:
                print('matchable failed to build')
                exit(1)

        # then build and install the data reader
        build_data_reader_cmd = ['data_reader/scripts/build_and_install.py']
        build_data_reader_cmd.append('-j' + jobs)
        build_data_reader_cmd.append('-b')
        build_data_reader_cmd.append(data_reader_build_dir)
        build_data_reader_cmd.append('-i')
        build_data_reader_cmd.append(data_reader_install_dir)
        build_data_reader_cmd.append('-m')
        build_data_reader_cmd.append(abs_install_dir + '/lib/matchable/cmake')
        if incremental:
            build_data_reader_cmd.append('-r')
        if debug:
            build_data_reader_cmd.append('-d')
        if subprocess.run(build_data_reader_cmd).returncode != 0:
            print('data reader failed to build')
            print('command was: ' + ' '.join(build_data_reader_cmd))
            exit(1)

        data_reader = data_reader_install_dir + '/bin/data_reader'
        data_reader_data = data_reader_install_dir + '/share/matchmaker/data_reader/data'
        if data_dir is not None:
            data_reader_data = data_dir

        # the workspace is written anew from here on
        set_workspace_aside(build_dir)
        copy_cmake_files()

        # write each source as a dataset
        print('\n\nimporting datasets...\n')
        datasets_dir = workspace_dir + 'datasets'
        import_datasets_cmd = [data_reader_install_dir + '/bin/import_datasets', data_reader_data,
                               datasets_dir]
        if subprocess.run(import_datasets_cmd).returncode != 0:
            print('\nimport_datasets failed')
            print('  run command was: ' + ' '.join(import_datasets_cmd))
            exit(1)

        # bake each dataset written by hand beside them, a fork after its parent, for the base
        print('\n\nbaking datasets...\n')
        bake_datasets_cmd = [data_reader_install_dir + '/bin/bake_datasets', data_reader_data, datasets_dir,
                             kept_base(build_dir)]
        if subprocess.run(bake_datasets_cmd).returncode != 0:
            print('\nbake_datasets failed')
            print('  run command was: ' + ' '.join(bake_datasets_cmd))
            exit(1)

        # run the data reader, which writes the leaves and the generated arrays into the workspace
        print('\n\nreading data...\n')
        run_data_reader_cmd = [data_reader, data_reader_data, datasets_dir, kept_base(build_dir),
                               workspace_dir, jobs, leaf_budget, array_budget, array_form]
        if subprocess.run(run_data_reader_cmd).returncode != 0:
            print('\ndata_reader failed')
            print('\nbuild command was: ' + ' '.join(build_data_reader_cmd))
            print('  run command was: ' + ' '.join(run_data_reader_cmd))
            exit(1)

        print('\n\nmatchables are ready!')

    # generate code for the leaves the reader filled; a build that goes on from its workspace gets the
    # leaf table alone, which generate_code.py writes when it is out of date
    generate_code_cmd = [sys.executable, matchmaker_root + 'scripts/generate_code.py',
                         '-w', workspace_dir, '-l', leaf_list]
    if not reader_runs:
        generate_code_cmd.append('-p')
    if subprocess.run(generate_code_cmd).returncode != 0:
        print('generate_code.py failed')
        exit(1)

    if reader_runs:
        finish_workspace(build_dir)



    os.chdir(build_dir)

    print('\n\nMATCHMAKER!\n\nbegin matchmaker build - this will take a while...\n\n')

    cmake_cmd = ['cmake', '-DCMAKE_INSTALL_PREFIX=' + abs_install_dir]
    cmake_cmd += generator_args('.')
    cmake_cmd += launcher_args()

    if debug:
        cmake_cmd.append('-DCMAKE_BUILD_TYPE=Debug')
    else:
        cmake_cmd.append('-DCMAKE_BUILD_TYPE=Release')

    cmake_cmd.append('-DMATCHMAKER_ROOT=' + matchmaker_root)

    cmake_cmd.append('-DEXPORT_ALL=' + ('ON' if export else 'OFF'))
    cmake_cmd.append('-DMM_LINKER=' + linker)
    cmake_cmd.append('-DARRAY_FORM=' + array_form)

    cmake_cmd.append('-Dmatchable_DIR=' + abs_install_dir + '/lib/matchable/cmake')
    cmake_cmd.append(workspace_dir)

    if subprocess.run(cmake_cmd).returncode != 0:
        print('cmake failed')
        os.chdir(start_dir)
        exit(1)

    if subprocess.run(['cmake', '--build', '.', '-j', jobs]).returncode != 0:
        print('build failed')
        os.chdir(start_dir)
        exit(1)

    if subprocess.run(['cmake', '--install', '.']).returncode != 0:
        print('install failed, trying sudo cmake --install ...')
        if subprocess.run(['sudo', 'cmake', '--install', '.']).returncode != 0:
            print('sudo cmake --install failed')
            os.chdir(start_dir)
            exit(1)

    os.chdir(start_dir)



def main():
    try:
        opts, args = getopt.getopt(sys.argv[1:], 'hb:i:rfj:desSD:',
                ['help', 'root=', 'build_dir=', 'install_dir=', 'incremental',
                 'fresh_data', 'jobs=',
                 'debug', 'export', 'base=', 'skip_tests', 'data_dir=', 'time_compiles=',
                 'linker=', 'leaf_budget=', 'array_budget=', 'array_form=', 'toolchain=',
                 'system_compiler'])
    except getopt.GetoptError as err:
        print(err)
        usage()
        sys.exit(2)

    incremental = False
    fresh_data = False
    jobs = str(multiprocessing.cpu_count())
    build_dir = ''
    install_dir = ''
    debug = False
    export = False
    base = None
    skip_tests = False
    data_dir = None
    time_compiles = None
    linker = ''
    leaf_budget = '170'
    array_budget = '1000000'
    array_form = 'binary'
    toolchain = None
    system_compiler = False
    root = None
    defines = []

    for o, a in opts:
        if o in ('-h', '--help'):
            usage()
            sys.exit()
        elif o in ('-r', '--incremental'):
            incremental = True
        elif o in ('-f', '--fresh_data'):
            fresh_data = True
        elif o in ('-j', '--jobs'):
            jobs = a
        elif o in ('-b', '--build_dir'):
            build_dir = a
        elif o in ('-i', '--install_dir'):
            install_dir = a
        elif o == '--base':
            if not os.path.isfile(a):
                print('--base must name a base\'s file: no file at ' + a)
                print_bases()
                sys.exit(2)
            base = os.path.abspath(a)
        elif o in ('-d', '--debug'):
            debug = True
        elif o in ('-e', '--export'):
            export = True
        elif o in ('-s', '--skip_tests'):
            skip_tests = True
        elif o == '--data_dir':
            data_dir = os.path.abspath(a)
        elif o == '--time_compiles':
            time_compiles = os.path.abspath(a)
        elif o == '--linker':
            linker = a
        elif o == '--leaf_budget':
            if not a.isdigit() or int(a) < 1:
                print('--leaf_budget must be a whole number of at least 1')
                sys.exit(2)
            leaf_budget = a
        elif o == '--array_budget':
            if not a.isdigit() or int(a) < 1:
                print('--array_budget must be a whole number of at least 1')
                sys.exit(2)
            array_budget = a
        elif o == '--array_form':
            if a not in ('binary', 'text'):
                print('--array_form must be binary or text')
                sys.exit(2)
            array_form = a
        elif o == '--toolchain':
            toolchain = os.path.abspath(a)
        elif o in ('-S', '--system_compiler'):
            system_compiler = True
        elif o == '--root':
            if a == '':
                print('--root must name a folder')
                sys.exit(2)
            root = a
        elif o == '-D':
            defines.append(a)
        else:
            assert False, "unhandled option"

    if fresh_data:
        incremental = True
    if base is not None and incremental:
        print('--base is for a build from nothing: -r and -f go on with the base their build directory '
              'keeps')
        sys.exit(2)
    if not jobs.isdigit() or int(jobs) < 1:
        print('--jobs must be a whole number of at least 1')
        sys.exit(2)
    if system_compiler and toolchain is not None:
        print('--toolchain names the pinned toolchain and can\'t be combined with -S')
        sys.exit(2)
    if toolchain is not None and not os.path.exists(os.path.join(toolchain, 'bin', 'clang++')):
        print('--toolchain must name an LLVM install: no bin/clang++ in ' + toolchain)
        sys.exit(2)

    build_dir = absolute_build_dir(build_dir)
    if incremental and os.path.exists(two_stage_dir(build_dir)):
        print(two_stage_dir(build_dir) + ' holds the first stage of a build made in two stages; a build')
        print('keeps to one directory now, so start fresh: leave out -r and -f, and both directories are')
        print('removed and built anew')
        sys.exit(1)
    if incremental and not os.path.isfile(kept_base(build_dir)):
        print(build_dir + ' keeps no base, the list of what its library is built from, so it holds no')
        print('build for -r or -f to go on with: build from nothing first, with --base in their place')
        sys.exit(1)
    if not system_compiler and cmake_version() < (3, 21):
        print('building with the pinned toolchain needs cmake 3.21 or newer (-S: the system compiler)')
        sys.exit(2)
    if time_compiles is not None and os.name == 'nt':
        print('--time_compiles works on Linux and macOS')
        sys.exit(2)

    root, why = find_root(root)
    print('building into ' + root + ': ' + why, flush=True)
    if not can_write(root):
        print('the root can\'t be written; --root=<folder> names another')
        sys.exit(1)

    if system_compiler:
        print('building with the system compiler')
    else:
        if toolchain is None:
            toolchain = build_toolchain.ensure(jobs)
            if toolchain is None:
                sys.exit(1)
        use_toolchain(toolchain)
        if linker == '':
            linker = 'lld'
        print('building with the pinned toolchain in ' + toolchain)

    if not build_program(root, toolchain, jobs, debug, defines):
        sys.exit(1)
    if base is None and not incremental:
        print('\nthe program is built: ' + os.path.join(root, 'bin', 'matchmaker'))
        print('--base=<file> builds a library for it')
        print_bases()
        sys.exit(0)

    if time_compiles is not None:
        launcher = MATCHMAKER_ROOT + 'scripts/time_compile.py'
        os.environ['CMAKE_CXX_COMPILER_LAUNCHER'] = ';'.join([sys.executable, launcher])
        os.environ['MM_TIME_COMPILES'] = time_compiles
        print('timing each compile into ' + time_compiles)

    build_and_install(incremental, fresh_data, jobs, build_dir,
                      install_dir, debug, base, skip_tests, data_dir, export,
                      linker, leaf_budget, array_budget, array_form)

    exit(0)



if __name__ == "__main__":
    main()
