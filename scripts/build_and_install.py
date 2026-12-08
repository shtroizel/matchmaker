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
    print('options for building matchmaker:\n')
    print('    -h, --help                    print this message\n')
    print('    -b  --build_dir               build directory')
    print('                                    * default is <matchmaker root>/build')
    print('                                    * relative paths are relative to <matchmaker root>\n')
    print('    -i  --install_dir             install directory')
    print('                                    * default is <matchmaker root>/install')
    print('                                    * relative paths are relative to <build_dir>\n')
    print('    --toolchain=<dir>             the LLVM install holding the pinned toolchain')
    print('                                    * default: build_toolchain.py\'s, built first when it')
    print('                                      isn\'t there yet (once per user, about 7 CPU hours)')
    print('                                    * its clang, lld and libc++ build matchable, the data')
    print('                                      reader and the libraries')
    print('                                    * libc++ is linked into each library, so the install loads')
    print('                                      into programs built with any compiler')
    print('                                    * the tests build with the system compiler\n')
    print('    -S, --system_compiler         build with the system compiler in place of the toolchain')
    print('                                    * cmake\'s choice, which CC and CXX in the environment set')
    print('                                    * links with gold when installed, unless --linker\n')
    print('    -r  --retain                  continue the previous build')
    print('                                    * the data reader is skipped when the workspace exists,')
    print('                                      unless -f')
    print('                                    * compiles continue incrementally')
    print('                                    * a build made in two stages, which kept a second')
    print('                                      directory <build_dir>_stage_0, is started fresh: leave')
    print('                                      out -r and -l\n')
    print('    -l  --retain_leaves           retain most of previous build')
    print('                                    * the leaf table is regenerated')
    print('                                    * matchmaker interface is rebuilt')
    print('                                    * leaves are left alone')
    print('                                    * skips building of matchable')
    print('                                    * skips building and running of the data reader,')
    print('                                      unless -f\n')
    print('    -f  --force_stage_1           run the data reader again even when incremental')
    print('                                    * with -r or -l: the data reader is built and run again,')
    print('                                      and the workspace is written anew')
    print('                                    * a file that holds what it held keeps its time, so only')
    print('                                      what changed is compiled again')
    print('                                    * the earlier workspace is kept until the new one is whole:')
    print('                                      after a run that ended before that, the next run goes on')
    print('                                      from the earlier workspace\n')
    print('    -j  --jobs                    max jobs')
    print('                                    * default is cpu count [' +                                 \
            str(multiprocessing.cpu_count()) + ']\n')
    print('    -a, --atomic_libs             instead of multi-libs, each leaf gets its own lib')
    print('                                    * increases startup time for programs 80x')
    print('                                    * adds \'_atomic\' suffix to build_dir')
    print('                                    * adds \'_atomic\' suffix to library name in install_dir')
    print('                                    * avoidance recommended\n')
    print('    --dictionary=<usage>          which dictionary sources add words')
    print('                                    * all: every source (default)')
    print('                                    * reduced: all but 3201 SINGLE and COMPOUND')
    print('                                    * none: only the selected books')
    print('                                    * every source still annotates the words it finds\n')
    print('    --books=<books>               which books are included, adding their vocabulary')
    print('                                    * all: every book (default)')
    print('                                    * or a comma separated list of: ' + ', '.join(BOOKS) + '\n')
    print('    -q, --q                       q only')
    print('                                    * same as --dictionary=none --books=Crumbs')
    print('                                    * builds much faster')
    print('                                    * adds \'_q\' suffix to build_dir')
    print('                                    * adds \'_q\' suffix to library name in install_dir\n')
    print('    -d, --debug                   debug build\n')
    print('    -e, --export                  export every symbol, for loading units of words at run time')
    print('                                    * units are compiled with MATCHABLE_UNLOADABLE against the')
    print('                                      type header installed per leaf in leaf_types/')
    print('                                    * programs start slower and the link needs more memory\n')
    print('    -s, --skip_tests              skip the tests run before the data reader')
    print('                                    * tests are in <matchmaker root>/test, built in Release')
    print('                                    * every label but mini_build, which is a whole build\n')
    print('    --data_dir=<dir>              data to build from in place of data_reader/data')
    print('                                    * the importers and the data reader read it')
    print('                                    * same layout as the unpacked data_reader/data')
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
    print('                                    * takes effect when the data reader runs: a new build,')
    print('                                      or -r with -f\n')
    print('    --time_compiles=<file>        append "<seconds> <peak RSS KB> <source>" to file per compile')
    print('                                    * covers matchable, the data reader and the libraries')
    print('                                    * turning it on or off for a kept build (-r, -l) compiles')
    print('                                      everything again; changing the file does not')
    print('                                    * Linux and macOS\n')



BOOKS = ['Crumbs']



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
    print('run, and -f runs the data reader again\n')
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
    os.environ['CMAKE_TOOLCHAIN_FILE'] = os.path.join(
            os.path.dirname(os.path.realpath(__file__)), '..', 'workspace_common', 'pinned_toolchain.cmake')



def cmake_version():
    words = subprocess.run(['cmake', '--version'], stdout=subprocess.PIPE).stdout.decode().split()
    return tuple(int(n) for n in words[2].split('-')[0].split('.')[:2])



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



MATCHMAKER_ROOT = os.path.dirname(os.path.realpath(__file__)) + '/../'



def named_build_dir(build_dir, q, atomic_libs):
    suffix = ''
    if q:
        suffix = '_q'
    if atomic_libs:
        suffix = suffix + '_atomic'

    if build_dir == '':
        build_dir = MATCHMAKER_ROOT + 'build'
    if build_dir[0] != '/':
        build_dir = MATCHMAKER_ROOT + build_dir
    while build_dir[-1] == '/':
        build_dir = build_dir[:-1]
    return build_dir + suffix + '/'



# where a build made in two stages kept its first stage, beside the build directory
def two_stage_dir(build_dir):
    return build_dir[:-1] + '_stage_0'



def build_and_install(retain, retain_leaves, force_stage_1, jobs,
                      build_dir, install_dir, atomic_libs, q, debug, dictionary, books, skip_tests,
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
        if not retain and not retain_leaves:
            for earlier in [two_stage_dir(build_dir), build_dir]:
                if os.path.exists(earlier):
                    shutil.rmtree(earlier)
        if not os.path.exists(build_dir):
            os.makedirs(build_dir)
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
    new_build = not retain or not workspace_exists
    reader_runs = force_stage_1 or (new_build and not retain_leaves)
    if new_build or force_stage_1:

        if not reader_runs and not workspace_exists:
            os.makedirs(workspace_dir)
            copy_cmake_files()

        if new_build and not retain_leaves and not skip_tests:
            if not run_tests(matchmaker_root, build_dir + 'test_build', jobs):
                os.chdir(start_dir)
                exit(1)

        if new_build and not retain_leaves:

            # first build and install matchable, which is installed with matchmaker
            print('\n\nbuild and install matchable:\n\n')

            build_matchable_cmd = ['matchable/scripts/build_and_install.py']
            build_matchable_cmd.append('-j' + jobs)
            build_matchable_cmd.append('-l')
            build_matchable_cmd.append('-b')
            build_matchable_cmd.append(matchable_build_dir)
            build_matchable_cmd.append('-i')
            build_matchable_cmd.append(abs_install_dir)
            if subprocess.run(build_matchable_cmd).returncode != 0:
                print('matchable failed to build')
                exit(1)

        if reader_runs:

            # then build and install the data reader
            build_data_reader_cmd = ['data_reader/scripts/build_and_install.py']
            build_data_reader_cmd.append('-j' + jobs)
            build_data_reader_cmd.append('-b')
            build_data_reader_cmd.append(data_reader_build_dir)
            build_data_reader_cmd.append('-i')
            build_data_reader_cmd.append(data_reader_install_dir)
            build_data_reader_cmd.append('-m')
            build_data_reader_cmd.append(abs_install_dir + '/lib/matchable/cmake')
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

            # run the data reader, which writes the leaves and the generated arrays into the workspace
            print('\n\nreading data...\n')
            run_data_reader_cmd = [data_reader, data_reader_data, datasets_dir, workspace_dir, jobs,
                                   dictionary, books, leaf_budget, array_budget, array_form]
            if subprocess.run(run_data_reader_cmd).returncode != 0:
                print('\ndata_reader failed')
                print('\nbuild command was: ' + ' '.join(build_data_reader_cmd))
                print('  run command was: ' + ' '.join(run_data_reader_cmd))
                exit(1)

        print('\n\nmatchables are ready!')

        # generate code for the leaves the reader filled
        generate_code_cmd = [sys.executable, matchmaker_root + 'scripts/generate_code.py',
                             '-w', workspace_dir, '-l', leaf_list]
        if retain_leaves and not force_stage_1:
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

    if q:
        cmake_cmd.append('-Dq=ON')

    if atomic_libs:
        cmake_cmd.append('-DATOMIC_LIBS=ON')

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
        opts, args = getopt.getopt(sys.argv[1:], 'hb:i:rlfj:aqdesS',
                ['help', 'build_dir=', 'install_dir=', 'retain', 'retain_leaves',
                 'force_stage_1', 'jobs=', 'atomic_libs', 'q',
                 'debug', 'export', 'dictionary=', 'books=', 'skip_tests', 'data_dir=', 'time_compiles=',
                 'linker=', 'leaf_budget=', 'array_budget=', 'array_form=', 'toolchain=',
                 'system_compiler'])
    except getopt.GetoptError as err:
        print(err)
        usage()
        sys.exit(2)

    retain = False
    retain_leaves = False
    force_stage_1 = False
    jobs = str(multiprocessing.cpu_count())
    build_dir = ''
    install_dir = ''
    atomic_libs = False
    q = False
    debug = False
    export = False
    dictionary = None
    books = None
    skip_tests = False
    data_dir = None
    time_compiles = None
    linker = ''
    leaf_budget = '170'
    array_budget = '1000000'
    array_form = 'binary'
    toolchain = None
    system_compiler = False

    for o, a in opts:
        if o in ('-h', '--help'):
            usage()
            sys.exit()
        elif o in ('-r', '--retain'):
            retain = True
        elif o in ('-l', '--retain_leaves'):
            retain_leaves = True
        elif o in ('-f', '--force_stage_1'):
            force_stage_1 = True
        elif o in ('-j', '--jobs'):
            jobs = a
        elif o in ('-b', '--build_dir'):
            build_dir = a
        elif o in ('-i', '--install_dir'):
            install_dir = a
        elif o in ('-a', '--atomic_libs'):
            atomic_libs = True
        elif o in ('-q', '--q'):
            q = True
        elif o == '--dictionary':
            dictionary = a
        elif o == '--books':
            books = a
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
        else:
            assert False, "unhandled option"

    if dictionary not in (None, 'all', 'reduced', 'none'):
        print('--dictionary must be one of: all, reduced, none')
        sys.exit(2)
    if q and dictionary not in (None, 'none'):
        print('-q builds with --dictionary=none and can\'t be combined with --dictionary=' + dictionary)
        sys.exit(2)
    if dictionary is None:
        dictionary = 'none' if q else 'all'

    if books is not None and books != 'all':
        selected = books.split(',')
        for book in selected:
            if book not in BOOKS:
                print('--books must be all or a comma separated list of: ' + ', '.join(BOOKS))
                sys.exit(2)
        books = ','.join([b for b in BOOKS if b in selected])
    if q and books not in (None, 'Crumbs'):
        print('-q builds with --books=Crumbs and can\'t be combined with --books=' + books)
        sys.exit(2)
    if books is None:
        books = 'Crumbs' if q else 'all'

    if not jobs.isdigit() or int(jobs) < 1:
        print('--jobs must be a whole number of at least 1')
        sys.exit(2)

    build_dir = named_build_dir(build_dir, q, atomic_libs)
    if (retain or retain_leaves) and os.path.exists(two_stage_dir(build_dir)):
        print(two_stage_dir(build_dir) + ' holds the first stage of a build made in two stages; a build')
        print('keeps to one directory now, so start fresh: leave out -r and -l, and both directories are')
        print('removed and built anew')
        sys.exit(1)

    if system_compiler:
        if toolchain is not None:
            print('--toolchain names the pinned toolchain and can\'t be combined with -S')
            sys.exit(2)
        print('building with the system compiler')
    else:
        if toolchain is not None and not os.path.exists(os.path.join(toolchain, 'bin', 'clang++')):
            print('--toolchain must name an LLVM install: no bin/clang++ in ' + toolchain)
            sys.exit(2)
        if cmake_version() < (3, 21):
            print('building with the pinned toolchain needs cmake 3.21 or newer (-S: the system compiler)')
            sys.exit(2)
        if toolchain is None:
            toolchain = build_toolchain.ensure(jobs)
            if toolchain is None:
                sys.exit(1)
        use_toolchain(toolchain)
        if linker == '':
            linker = 'lld'
        print('building with the pinned toolchain in ' + toolchain)

    if time_compiles is not None:
        if os.name == 'nt':
            print('--time_compiles works on Linux and macOS')
            sys.exit(2)
        launcher = os.path.join(os.path.dirname(os.path.realpath(__file__)), 'time_compile.py')
        os.environ['CMAKE_CXX_COMPILER_LAUNCHER'] = ';'.join([sys.executable, launcher])
        os.environ['MM_TIME_COMPILES'] = time_compiles
        print('timing each compile into ' + time_compiles)

    build_and_install(retain, retain_leaves, force_stage_1, jobs, build_dir,
                      install_dir, atomic_libs, q, debug, dictionary, books, skip_tests, data_dir, export,
                      linker, leaf_budget, array_budget, array_form)

    exit(0)



if __name__ == "__main__":
    main()
