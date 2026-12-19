#!/usr/bin/env python3

import os
import multiprocessing
import shutil
import subprocess
import sys
import getopt




def usage():
    print('options for building completable:\n')
    print('    -h, --help                print this message\n')
    print('    -b  --build_dir           build directory')
    print('                                * defaults to <completable root>/build')
    print('                                * relative paths are relative to <completable root>\n')
    print('    -i  --install_dir         install directory')
    print('                                * defaults to <completable root>/install')
    print('                                * relative paths are relative to build_dir\n')
    print('    -c  --clang               force use of clang compiler (defaults to system compiler)\n')
    print('    -d  --debug               debug build (default is release)\n')


def build_and_install(build_dir, install_dir, use_clang, debug):
    start_dir = os.getcwd()

    completable_root = os.path.dirname(os.path.realpath(__file__)) + '/../'
    os.chdir(completable_root)

    if build_dir == '':
        build_dir = completable_root + '/build'
    while build_dir[-1] == '/':
        build_dir = build_dir[:-1]

    if install_dir == '':
        install_dir = completable_root + '/install'
    while install_dir[-1] == '/':
        install_dir = install_dir[:-1]

    shutil.rmtree(build_dir, ignore_errors=True)
    os.makedirs(build_dir)
    os.chdir(build_dir)

    if not os.path.exists(install_dir):
        os.makedirs(install_dir)

    cmake_cmd = ['cmake', '-DCMAKE_INSTALL_PREFIX=' + install_dir]
    if use_clang:
        cmake_cmd.append('-DCMAKE_C_COMPILER=/usr/bin/clang')
        cmake_cmd.append('-DCMAKE_CXX_COMPILER=/usr/bin/clang++')

    if debug:
        cmake_cmd.append('-DCMAKE_BUILD_TYPE=Debug')
    else:
        cmake_cmd.append('-DCMAKE_BUILD_TYPE=Release')

    cmake_cmd.append(completable_root)

    if subprocess.run(cmake_cmd).returncode != 0:
        print('cmake failed')
        os.chdir(start_dir)
        exit(1)

    jobs = str(multiprocessing.cpu_count())

    if subprocess.run(['make', '-j' + jobs]).returncode != 0:
        print('make failed')
        os.chdir(start_dir)
        exit(1)

    if os.access(install_dir, os.W_OK):
        if subprocess.run(['make', '-j' + jobs, 'install']).returncode != 0:
            print('make install failed')
            os.chdir(start_dir)
            exit(1)
    else:
        if subprocess.run(['sudo', 'make', '-j' + jobs, 'install']).returncode != 0:
            print('make install failed')
            os.chdir(start_dir)
            exit(1)

    os.chdir(start_dir)



def main():
    try:
        opts, args = getopt.getopt(sys.argv[1:], 'hcb:i:d',
                ['help', 'clang', 'build_dir=', 'install_dir=', 'debug'])
    except getopt.GetoptError as err:
        print(err)
        usage()
        sys.exit(2)

    use_clang = False
    build_dir = ''
    install_dir = ''
    debug = False

    for o, a in opts:
        if o in ('-h', '--help'):
            usage()
            sys.exit()
        elif o in ('-c', '--clang'):
            use_clang = True
        elif o in ('-b', '--build_dir'):
            build_dir = a
        elif o in ('-i', '--install_dir'):
            install_dir = a
        elif o in ('-d', '--debug'):
            debug = True
        else:
            assert False, "unhandled option"


    build_and_install(build_dir, install_dir, use_clang, debug)

    exit(0)



if __name__ == "__main__":
    main()
