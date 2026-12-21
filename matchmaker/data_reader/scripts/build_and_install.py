#!/usr/bin/env python3

import os
import multiprocessing
import shutil
import subprocess
import sys
import getopt
from shutil import which


def usage():
    print('options for building data_reader:\n')
    print('    -h, --help            print this message\n')
    print('    -b  --build-dir       build directory')
    print('                            * defaults to <data_reader root>/build')
    print('                            * relative paths are relative to <data_reader root>\n')
    print('    -i  --install-dir     install directory')
    print('                            * defaults to <data_reader root>/install')
    print('                            * relative paths are relative to <build-dir>\n')
    print('    -m  --matchable-dir   matchable install directory')
    print('                            * /path/to/matchable_install_prefix/lib/matchable/cmake\n')
    print('    --data-dir=<dir>      the folder that holds the data')
    print('                            * defaults to <data_reader root>/data')
    print('                            * each archive in it is unpacked into the install directory, in')
    print('                              the folder it lies in, and every other file is installed to its')
    print('                              place beside what the archives hold\n')
    print('    -c  --clang           force use of clang compiler')
    print('                            * system compiler used by default\n')
    print('    -d  --debug           debug build')
    print('                            * default is release\n')
    print('    -r, --incremental     go on with the build directory and compile what is out of date')
    print('                            * default: the build directory is removed and everything is built')
    print('                            * the install directory is written anew either way, so its')
    print('                              unpacked data holds what the archives hold\n')
    print('    -j  --jobs            max jobs')
    print('                            * default is cpu count [' + str(multiprocessing.cpu_count()) + ']\n')



def build_and_install(build_dir, install_dir, matchable_dir, use_clang, debug, jobs, incremental,
                      data_dir):
    start_dir = os.getcwd()

    data_reader_root = os.path.dirname(os.path.realpath(__file__)) + '/../'
    os.chdir(data_reader_root)

    if build_dir == '':
        build_dir = data_reader_root + '/build'
    while build_dir[-1] == '/':
        build_dir = build_dir[:-1]

    if install_dir == '':
        install_dir = data_reader_root + '/install'
    while install_dir[-1] == '/':
        install_dir = install_dir[:-1]

    while matchable_dir[-1] == '/':
        matchable_dir = matchable_dir[:-1]

    build_dir = build_dir + '/'
    install_dir = install_dir + '/'

    if not incremental:
        shutil.rmtree(build_dir, ignore_errors=True)
    os.makedirs(build_dir, exist_ok=True)
    os.chdir(build_dir)

    shutil.rmtree(install_dir, ignore_errors=True)
    os.makedirs(install_dir)

    cmake_cmd = ['cmake', '-DCMAKE_INSTALL_PREFIX=' + install_dir]
    cmake_cmd.append('-Dmatchable_DIR=' + matchable_dir)
    if data_dir is not None:
        cmake_cmd.append('-DDATA=' + data_dir)
    # a kept build directory caches the compile launcher, so each configure sets it again
    cmake_cmd.append('-DCMAKE_CXX_COMPILER_LAUNCHER=' + os.environ.get('CMAKE_CXX_COMPILER_LAUNCHER', ''))

    if use_clang:
        clang_c = which('clang')
        clang_cxx = which('clang++')
        if clang_c is None or clang_cxx is None:
            print('search for clang compiler failed')
            exit(1)
        cmake_cmd.append('-DCMAKE_C_COMPILER=' + clang_c)
        cmake_cmd.append('-DCMAKE_CXX_COMPILER=' + clang_cxx)

    if debug:
        cmake_cmd.append('-DCMAKE_BUILD_TYPE=Debug')
    else:
        cmake_cmd.append('-DCMAKE_BUILD_TYPE=Release')

    cmake_cmd.append(data_reader_root)

    if subprocess.run(cmake_cmd).returncode != 0:
        print('cmake failed')
        os.chdir(data_reader_root)
        exit(1)

    if subprocess.run(['make', '-j' + jobs, 'install']).returncode != 0:
        print('make failed')
        os.chdir(data_reader_root)
        exit(1)

    os.chdir(start_dir)



def main():
    try:
        opts, args = getopt.getopt(sys.argv[1:], 'hcb:i:m:dj:r',
                                   ['help', 'clang', 'build-dir=', 'install-dir=', 'matchable-dir=',
                                    'debug', 'jobs=', 'incremental', 'data-dir='])
    except getopt.GetoptError as err:
        print(err)
        usage()
        sys.exit(2)

    use_clang = False
    build_dir = ''
    install_dir = ''
    matchable_dir = ''
    debug = False
    jobs = str(multiprocessing.cpu_count())
    incremental = False
    data_dir = None

    for o, a in opts:
        if o in ('-h', '--help'):
            usage()
            sys.exit()
        elif o in ('-c', '--clang'):
            use_clang = True
        elif o in ('-b', '--build-dir'):
            build_dir = a
        elif o in ('-i', '--install-dir'):
            install_dir = a
        elif o in ('-m', '--matchable-dir'):
            matchable_dir = a
        elif o in ('-d', '--debug'):
            debug = True
        elif o in ('-j', '--jobs'):
            jobs = a
        elif o in ('-r', '--incremental'):
            incremental = True
        elif o == '--data-dir':
            data_dir = os.path.abspath(a)
        else:
            assert False, "unhandled option"

    build_and_install(build_dir, install_dir, matchable_dir, use_clang, debug, jobs, incremental,
                      data_dir)

    exit(0)



if __name__ == "__main__":
    main()
