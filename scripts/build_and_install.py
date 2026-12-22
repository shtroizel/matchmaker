#!/usr/bin/env python3

import os
import multiprocessing
import shlex
import shutil
import subprocess
import sys

from shutil import which

import build_toolchain
import root


def usage():
    print('build_and_install.py builds the program into a root, the one folder a build installs into, and')
    print('then has the program build a library when it is asked for one, in one of three ways:\n')
    print('    build_and_install.py [option]...')
    print('        the program alone, <root>/bin/matchmaker')
    print('    build_and_install.py --base=<file> [option]...')
    print('        from nothing: removes the build directory and builds everything the base lists')
    print('    build_and_install.py -r [option]...')
    print('        incremental: goes on with the build directory and compiles what is out of date')
    print('    build_and_install.py -f [option]...')
    print('        incremental, and reads the data again: the data reader runs, and what it wrote anew is')
    print('        compiled\n')
    print('the script reads the options below and hands every other argument to the program, which reads')
    print('them once it is built:\n')
    print('    * <root>/bin/matchmaker -h lists the options of a library\'s build')
    print('    * the script names the arguments it hands over before it builds anything, so a mistyped')
    print('      one shows before a toolchain is built')
    print('    * a library is built from the data of the root, <root>/data, which the program fills')
    print('      from matchmaker/data_reader/data of this tree first: the script hands that folder')
    print('      over as --fill=<folder>\n')
    print('    -h, --help                    print this message\n')
    root.usage()
    print('                                    * the program is built in <root>/build and installed as')
    print('                                      <root>/bin/matchmaker')
    print('                                    * the pinned toolchain lies in <root>/toolchain\n')
    print('    -D<name>=<value>              handed to the program\'s cmake as given (repeat to give')
    print('                                  several)')
    print('                                    * -Dncurses=OFF builds without the terminal windows')
    print('                                    * -Dfltk=OFF builds without the window')
    print('                                    * -Ddiggable_images=<folder> installs the pictures')
    print('                                    * <root>/build keeps each one until it is given again\n')
    print('    --base=<file>                 the base to build, which the program reads: the file that')
    print('                                  lists the datasets and the books a library is built from')
    print('                                    * matchmaker/data_reader/data/lists holds the ones that')
    print('                                      come with matchmaker: ' +
          ', '.join(sorted(os.listdir(BASES_DIR))))
    print('                                    * q, the Crumbs book annotated by the dictionaries, builds')
    print('                                      much faster than all, every dataset and the book')
    print('                                    * the script looks for the file before it builds anything\n')
    print('    -b  --build-dir               the library\'s build directory')
    print('                                    * default is <repository>/matchmaker/build')
    print('                                    * relative paths are relative to <repository>/matchmaker\n')
    print('    -i  --install-dir             the library\'s install directory')
    print('                                    * default is <repository>/matchmaker/install')
    print('                                    * relative paths are relative to <build-dir>\n')
    print('    -S, --system-compiler         build with the system compiler in place of the pinned')
    print('                                  toolchain')
    print('                                    * cmake\'s choice, which CC and CXX in the environment set')
    print('                                    * without -S the toolchain builds the program, and the')
    print('                                      program builds a library with the toolchain that built')
    print('                                      it')
    print('                                    * the toolchain is built first when the root has none')
    print('                                      yet (once per root, about 7 CPU hours;')
    print('                                      build_toolchain.py -h says more)')
    print('                                    * the tests build with the system compiler\n')
    print('    -j  --jobs                    max jobs, for the toolchain, the program and the library')
    print('                                    * default is cpu count [' +                                 \
            str(multiprocessing.cpu_count()) + ']\n')
    print('    -d, --debug                   debug build, of the program and of the library\n')
    print('    -s, --skip-tests              skip the tests run before a library is built from nothing')
    print('                                    * the tests are those of this tree,')
    print('                                      <repository>/matchmaker/test: without -s the script hands')
    print('                                      the folder to the program, which builds and runs them')
    print('                                    * every label but mini_build, which is a whole build\n')



# Ninja limits how many leaf libraries link at once; a build directory keeps the generator it was made with
def generator_args(build_dir):
    if os.path.exists(os.path.join(build_dir, 'CMakeCache.txt')):
        return []
    if os.name == 'nt' or which('ninja') is not None:
        return ['-G', 'Ninja']
    return []



# cmake reads its toolchain file from the environment, so the program is configured with the pinned
# toolchain
def use_toolchain(toolchain):
    os.environ['MM_TOOLCHAIN'] = toolchain
    os.environ['CMAKE_TOOLCHAIN_FILE'] = MATCHMAKER_ROOT + 'workspace_common/pinned_toolchain.cmake'



def cmake_version():
    words = subprocess.run(['cmake', '--version'], stdout=subprocess.PIPE).stdout.decode().split()
    return tuple(int(n) for n in words[2].split('-')[0].split('.')[:2])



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
def build_program(where, toolchain, jobs, debug, defines):
    print('\n\nbuild and install the program:\n\n', flush=True)
    build_dir = os.path.join(where, 'build')
    if os.path.exists(os.path.join(build_dir, 'CMakeCache.txt')) \
            and cached(build_dir, 'MM_TOOLCHAIN') != toolchain:
        print('the program was built with another compiler: removing ' + build_dir, flush=True)
        shutil.rmtree(build_dir)
    cmake_cmd = ['cmake', '-S', root.REPOSITORY + '/program', '-B', build_dir,
                 '-DCMAKE_INSTALL_PREFIX=' + where,
                 '-DCMAKE_BUILD_TYPE=' + ('Debug' if debug else 'Release')]
    cmake_cmd += generator_args(build_dir)
    cmake_cmd += ['-D' + define for define in defines]
    for cmd in [cmake_cmd, ['cmake', '--build', build_dir, '-j', jobs], ['cmake', '--install', build_dir]]:
        if subprocess.run(cmd).returncode != 0:
            print('building the program failed')
            print('command was: ' + ' '.join(cmd))
            return False
    return True



MATCHMAKER_ROOT = root.REPOSITORY + '/matchmaker/'
BASES_DIR = MATCHMAKER_ROOT + 'data_reader/data/lists/'



# says which bases come with matchmaker, each by the path of its file from the current directory
def print_bases():
    print('these come with matchmaker:')
    for name in sorted(os.listdir(BASES_DIR)):
        print('    ' + os.path.relpath(BASES_DIR + name))



# the build directory given, or the default, as an absolute path
def absolute_build_dir(build_dir):
    if build_dir == '':
        build_dir = MATCHMAKER_ROOT + 'build'
    if build_dir[0] != '/':
        build_dir = MATCHMAKER_ROOT + build_dir
    return build_dir.rstrip('/') or '/'



# the install directory given, or the default, as an absolute path
def absolute_install_dir(install_dir, build_dir):
    if install_dir == '':
        install_dir = MATCHMAKER_ROOT + 'install'
    if install_dir[0] != '/':
        install_dir = build_dir + '/' + install_dir
    return install_dir.rstrip('/') or '/'



# the script's own options, each with its letter, its long name and whether a value follows it
OWN_OPTIONS = (('h', 'help', False), ('S', 'system-compiler', False), ('s', 'skip-tests', False),
               ('d', 'debug', False), ('j', 'jobs', True), ('b', 'build-dir', True),
               ('i', 'install-dir', True), (None, 'root', True), ('D', None, True))
# what the program takes as asking for a library: the script looks for these among the arguments it hands
# over, to tell whether the program is to be started
ASKING_FOR_A_LIBRARY = ('--base', '-r', '--incremental', '-f', '--fresh-data')



class Mistake(Exception):
    pass



# The command line as the script's own options, each a pair of its long name, or its letter when it has no
# long name, and its value, and the arguments the script leaves unread, both in the order given. A value
# follows a long name after = or as the next argument, and a letter at once or as the next argument;
# letters without a value can share a hyphen
def split_arguments(arguments):
    by_letter = {letter: (name or letter, valued) for letter, name, valued in OWN_OPTIONS if letter}
    by_name = {name: valued for _, name, valued in OWN_OPTIONS if name}
    own, unread, pending = [], [], list(arguments)
    while pending:
        argument = pending.pop(0)
        name, given, value = argument[2:].partition('=')
        if argument.startswith('--') and name in by_name:
            if by_name[name] and not given:
                if not pending:
                    raise Mistake('option --' + name + ' requires argument')
                value = pending.pop(0)
            elif given and not by_name[name]:
                raise Mistake('option --' + name + ' must not have an argument')
            own.append((name, value))
        elif len(argument) > 1 and argument[0] == '-' and argument[1] in by_letter:
            name, valued = by_letter[argument[1]]
            value = argument[2:]
            if valued and not value:
                if not pending:
                    raise Mistake('option -' + argument[1] + ' requires argument')
                value = pending.pop(0)
            elif value and not valued:
                pending.insert(0, '-' + value)
                value = ''
            own.append((name, value))
        else:
            unread.append(argument)
    return own, unread



# the file --base names among the arguments the script hands over, or None when they name none
def base_among(arguments):
    for at, argument in enumerate(arguments):
        if argument.startswith('--base='):
            return argument[len('--base='):]
        if argument == '--base' and at + 1 < len(arguments):
            return arguments[at + 1]
    return None



def main():
    try:
        own, unread = split_arguments(sys.argv[1:])
    except Mistake as mistake:
        print(mistake)
        usage()
        sys.exit(2)

    help_asked = False
    jobs = str(multiprocessing.cpu_count())
    build_dir = ''
    install_dir = ''
    debug = False
    skip_tests = False
    toolchain = None
    system_compiler = False
    named_root = None
    defines = []

    for o, a in own:
        if o == 'help':
            help_asked = True
        elif o == 'jobs':
            jobs = a
        elif o == 'build-dir':
            build_dir = a
        elif o == 'install-dir':
            install_dir = a
        elif o == 'debug':
            debug = True
        elif o == 'skip-tests':
            skip_tests = True
        elif o == 'system-compiler':
            system_compiler = True
        elif o == 'root':
            if a == '':
                print('--root must name a folder')
                sys.exit(2)
            named_root = a
        elif o == 'D':
            defines.append(a)
        else:
            assert False, "unhandled option"

    base = base_among(unread)
    if base is not None and not os.path.isfile(base):
        print('--base must name a base\'s file: no file at ' + base)
        print_bases()
        sys.exit(2)
    if help_asked:
        usage()
        sys.exit()
    if not jobs.isdigit() or int(jobs) < 1:
        print('--jobs must be a whole number of at least 1')
        sys.exit(2)
    if not system_compiler and cmake_version() < (3, 21):
        print('building with the pinned toolchain needs cmake 3.21 or newer (-S: the system compiler)')
        sys.exit(2)

    where = root.start(named_root)
    if where is None:
        sys.exit(1)

    # the program reads a path from where it is started, which is where the script was
    library_asked = any(argument.split('=', 1)[0] in ASKING_FOR_A_LIBRARY for argument in unread)
    build_dir = absolute_build_dir(build_dir)
    handed = ['--build-dir=' + build_dir, '--install-dir=' + absolute_install_dir(install_dir, build_dir),
              '--jobs=' + jobs, '--fill=' + MATCHMAKER_ROOT + 'data_reader/data']
    if system_compiler:
        handed.append('--system-compiler')
    if debug:
        handed.append('--debug')
    if not skip_tests:
        handed.append('--tests=' + MATCHMAKER_ROOT + 'test')
    handed += unread
    if library_asked:
        print('the program reads these once it is built:')
        print('    ' + shlex.join(handed), flush=True)
    elif unread:
        print('no library is asked for (--base=<file>, -r or -f), so these stay unread: ' +
              shlex.join(unread), flush=True)

    if system_compiler:
        print('building with the system compiler')
    else:
        toolchain = build_toolchain.ensure(where, jobs)
        if toolchain is None:
            sys.exit(1)
        use_toolchain(toolchain)
        print('building with the pinned toolchain in ' + toolchain)

    if not build_program(where, toolchain, jobs, debug, defines):
        sys.exit(1)
    program = os.path.join(where, 'bin', 'matchmaker')
    if not library_asked:
        print('\nthe program is built: ' + program)
        print('--base=<file> builds a library for it')
        print_bases()
        sys.exit(0)

    sys.stdout.flush()
    os.execv(program, [program] + handed)



if __name__ == "__main__":
    main()
