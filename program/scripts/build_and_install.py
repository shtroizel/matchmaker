#!/usr/bin/env python3

import os
import multiprocessing
import shutil
import subprocess
import sys
import getopt




def usage():
    print('options for building the program:\n')
    print('    -h, --help                print this message\n')
    print('    -b  --build_dir           build directory')
    print('                                * defaults to <program folder>/build')
    print('                                * relative paths are relative to <program folder>\n')
    print('    -i  --install_dir         install directory')
    print('                                * defaults to <program folder>/install')
    print('                                * relative paths are relative to build_dir\n')
    print('    -c  --clang               force use of clang compiler (defaults to system compiler)\n')
    print('    -d  --debug               debug build (default is release)\n')
    print('    -D<name>=<value>          handed to cmake as given (repeat to give several)')
    print('                                * -Dncurses=OFF builds without the terminal windows')
    print('                                * -Dfltk=OFF builds without the window')
    print('                                * -Ddiggable_images=<folder> installs the pictures\n')


def build_and_install(build_dir, install_dir, use_clang, debug, defines):
    start_dir = os.getcwd()

    program_folder = os.path.dirname(os.path.realpath(__file__)) + '/../'
    os.chdir(program_folder)

    if build_dir == '':
        build_dir = program_folder + '/build'
    while build_dir[-1] == '/':
        build_dir = build_dir[:-1]

    if install_dir == '':
        install_dir = program_folder + '/install'
    while install_dir[-1] == '/':
        install_dir = install_dir[:-1]

    shutil.rmtree(build_dir, ignore_errors=True)
    os.makedirs(build_dir)
    os.chdir(build_dir)
    build_dir = os.getcwd()

    if not os.path.exists(install_dir):
        os.makedirs(install_dir)
    install_dir = os.path.abspath(install_dir)

    cmake_cmd = ['cmake', '-S', program_folder, '-B', build_dir, '-DCMAKE_INSTALL_PREFIX=' + install_dir]
    if use_clang:
        cmake_cmd.append('-DCMAKE_C_COMPILER=/usr/bin/clang')
        cmake_cmd.append('-DCMAKE_CXX_COMPILER=/usr/bin/clang++')

    if debug:
        cmake_cmd.append('-DCMAKE_BUILD_TYPE=Debug')
    else:
        cmake_cmd.append('-DCMAKE_BUILD_TYPE=Release')

    cmake_cmd += ['-D' + define for define in defines]

    if subprocess.run(cmake_cmd, cwd=start_dir).returncode != 0:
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
        opts, args = getopt.getopt(sys.argv[1:], 'hcb:i:dD:',
                ['help', 'clang', 'build_dir=', 'install_dir=', 'debug'])
    except getopt.GetoptError as err:
        print(err)
        usage()
        sys.exit(2)

    use_clang = False
    build_dir = ''
    install_dir = ''
    debug = False
    defines = []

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
        elif o == '-D':
            defines.append(a)
        else:
            assert False, "unhandled option"


    build_and_install(build_dir, install_dir, use_clang, debug, defines)

    exit(0)



if __name__ == "__main__":
    main()
