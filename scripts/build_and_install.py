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
    print('then has the program build a library, a base, when it is asked for one, in one of three ways:\n')
    print('    build_and_install.py [option]...')
    print('        the program alone, <root>/bin/matchmaker')
    print('    build_and_install.py --bake=<base> [option]...')
    print('        from nothing: removes the base\'s build directory and builds what its basespec names')
    print('    build_and_install.py --bake=<base> -r [option]...')
    print('        incremental: goes on with the base\'s build directory and compiles what is out of date')
    print('    build_and_install.py --bake=<base> -f [option]...')
    print('        incremental, and reads the data again: the data reader runs, and what it wrote anew is')
    print('        compiled\n')
    print('the script reads the options below and hands every other argument to the program, which reads')
    print('them once it is built:\n')
    print('    * <root>/bin/matchmaker -h lists the options of a library\'s build')
    print('    * the script names the arguments it hands over before it builds anything, so a mistyped')
    print('      one shows before a toolchain is built')
    print('    * without --bake=<base> the script starts no program and stops at such an argument')
    print('      before it builds anything')
    print('    * each option is an argument of its own: -r -f. A letter keeps its value at once or as')
    print('      the next argument, -j14 or -j 14, and the script stops at any other argument of one')
    print('      hyphen and several letters before it builds anything')
    print('    * a library is built from the data of the root, <root>/data, which the program fills')
    print('      from matchmaker/data_reader/data of this tree first: the script hands that folder')
    print('      over as --fill=<folder>\n')
    print('    -h, --help                    print this message\n')
    root.usage()
    print('                                    * the program is built in <root>/build and installed as')
    print('                                      <root>/bin/matchmaker')
    print('                                    * the pinned toolchain lies in <root>/toolchain')
    print('                                    * a root can be moved: the program is built again')
    print('                                      where the root then lies')
    print('                                    * a program that another source tree built, as a second')
    print('                                      clone or a clone that was moved, is built again from')
    print('                                      the tree this script lies in\n')
    print('    -D<name>=<value>              handed to the program\'s cmake as given (repeat to give')
    print('                                  several)')
    print('                                    * -Dncurses=OFF builds without the terminal windows')
    print('                                    * -Dfltk=OFF builds without the window')
    print('                                    * -Ddiggable_images=<folder> installs the pictures')
    print('                                    * <root>/build keeps each one until it is given again\n')
    print('    --bake=<base>                 the base to bake, from its basespec, which the program reads:')
    print('                                  a file of the root\'s data, <root>/data/basespecs, that names')
    print('                                  the datasets and the books a library is built from')
    print('                                    * matchmaker/data_reader/data/basespecs holds the ones that')
    print('                                      come with matchmaker: ' +
          ', '.join(sorted(os.listdir(BASESPECS_DIR))))
    print('                                    * q, the Crumbs book annotated by the dictionaries, builds')
    print('                                      much faster than all, every dataset and the book')
    print('                                    * the base is built in <root>/bases/<base>/build and')
    print('                                      installed into <root>/bases/<base>/A or B: the slot')
    print('                                      the file newest there doesn\'t name, which it names')
    print('                                      once the slot is whole')
    print('                                    * the script looks for the basespec before it builds\n')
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



# whether a build directory's cmake cache keeps this folder under a name
def keeps(build_dir, name, folder):
    kept = cached(build_dir, name)
    return kept is not None and os.path.isdir(kept) and os.path.samefile(kept, folder)



# how a build directory was made that this run can't go on with, or None: a build directory keeps the
# place, the source tree and the compiler it was made with, and cmake refuses one that lies in another
# place or that another tree made
def made_otherwise(build_dir, source, toolchain):
    if not keeps(build_dir, 'CMAKE_CACHEFILE_DIR', build_dir):
        return 'in another place'
    if not keeps(build_dir, 'CMAKE_HOME_DIRECTORY', source):
        return 'from another source tree'
    if cached(build_dir, 'MM_TOOLCHAIN') != toolchain:
        return 'with another compiler'
    return None



# builds the program in <root>/build and installs it into the root, as <root>/bin/matchmaker. cmake is
# started where the script was, so a folder in a define is read from there. A build directory made in
# another place, as that of a root that was moved, from another source tree, as by a second clone, or
# with another compiler than this run's is removed first
def build_program(where, toolchain, jobs, debug, defines):
    print('\n\nbuild and install the program:\n\n', flush=True)
    build_dir = os.path.join(where, 'build')
    source = root.REPOSITORY + '/program'
    if os.path.exists(os.path.join(build_dir, 'CMakeCache.txt')):
        how = made_otherwise(build_dir, source, toolchain)
        if how is not None:
            print('the program was built ' + how + ': removing ' + build_dir, flush=True)
            shutil.rmtree(build_dir)
    cmake_cmd = ['cmake', '-S', source, '-B', build_dir,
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
DATA_DIR = MATCHMAKER_ROOT + 'data_reader/data'
BASESPECS_DIR = DATA_DIR + '/basespecs/'



# says which basespecs come with matchmaker
def print_basespecs():
    print('these come with matchmaker: ' + ', '.join(sorted(os.listdir(BASESPECS_DIR))))



# the script's own options, each with its letter, its long name and whether a value follows it
OWN_OPTIONS = (('h', 'help', False), ('S', 'system-compiler', False), ('s', 'skip-tests', False),
               ('d', 'debug', False), ('j', 'jobs', True), (None, 'root', True), ('D', None, True))
# what the program takes as going on with a base's build: the script looks for these, and for --bake and
# --fill, among the arguments it hands over, to tell whether the program is to be started and whether it
# will find the basespec
GOES_ON = ('-r', '--incremental', '-f', '--fresh-data')
OWN_ARGUMENT = ': each option is an argument of its own, as in -r -f'



class Mistake(Exception):
    pass



# an argument that isn't one option: said alone, so the line stays in sight
class Refusal(Mistake):
    pass



# The command line as the script's own options, each a pair of its long name, or its letter when it has no
# long name, and its value, and the arguments the script leaves unread, both in the order given. A value
# follows a long name after = or as the next argument, and a letter at once or as the next argument.
# Each option is an argument of its own, as the program reads them: one hyphen with more behind it than
# a letter and its value is refused, whoever would have read it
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
                raise Refusal(argument + OWN_ARGUMENT)
            own.append((name, value))
        elif len(argument) > 2 and argument[0] == '-' and argument[1] != '-':
            raise Refusal(argument + OWN_ARGUMENT)
        else:
            unread.append(argument)
    return own, unread



# the value an option has among the arguments the script hands over, the last when it is given more than
# once, or None when it isn't given
def value_among(arguments, option):
    value = None
    for at, argument in enumerate(arguments):
        if argument.startswith(option + '='):
            value = argument[len(option) + 1:]
        elif argument == option and at + 1 < len(arguments):
            value = arguments[at + 1]
    return value



# What is wrong with the library asked for, as far as the script can tell before it builds anything, or
# None. The program says the same once it is built: -r and -f need the basespec's name, a name is no path,
# and a build from nothing needs the basespec, which the root's data holds or the fill brings. With no
# library asked for the program isn't started, so nothing would read an argument meant for it
def library_problem(unread, where):
    goes_on = [argument for argument in unread if argument in GOES_ON]
    name = value_among(unread, '--bake')
    if name is None:
        if goes_on:
            return goes_on[0] + ' is for building a library: --bake=<base> asks for one'
        if unread:
            return 'no library is asked for (--bake=<base>), so nothing reads: ' + shlex.join(unread)
        return None
    if name == '' or name[0] == '.' or '/' in name:
        return '--bake takes the name of a basespec, a file of <root>/data/basespecs: ' + name + ' is no name'
    if goes_on:
        return None
    origin = value_among(unread, '--fill') or DATA_DIR
    places = [os.path.join(where, 'data', 'basespecs'), os.path.join(origin, 'basespecs')]
    if any(os.path.isfile(os.path.join(place, name)) for place in places):
        return None
    return 'no basespec ' + name + ' in ' + places[0] + ' or in ' + places[1]



def main():
    try:
        own, unread = split_arguments(sys.argv[1:])
    except Refusal as refusal:
        print(refusal)
        sys.exit(2)
    except Mistake as mistake:
        print(mistake)
        usage()
        sys.exit(2)

    help_asked = False
    jobs = str(multiprocessing.cpu_count())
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

    if help_asked:
        usage()
        sys.exit()
    if not jobs.isdigit() or int(jobs) < 1:
        print('--jobs must be a whole number of at least 1')
        sys.exit(2)
    if not system_compiler and cmake_version() < (3, 21):
        print('building with the pinned toolchain needs cmake 3.21 or newer (-S: the system compiler)')
        sys.exit(2)

    problem = library_problem(unread, root.find(named_root)[0])
    if problem is not None:
        print(problem)
        print_basespecs()
        sys.exit(2)

    where = root.start(named_root)
    if where is None:
        sys.exit(1)

    # the program reads a path from where it is started, which is where the script was
    library_asked = value_among(unread, '--bake') is not None
    handed = ['--jobs=' + jobs, '--fill=' + DATA_DIR]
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
        print('--bake=<base> builds a library for it')
        print_basespecs()
        sys.exit(0)

    sys.stdout.flush()
    os.execv(program, [program] + handed)



if __name__ == "__main__":
    main()
