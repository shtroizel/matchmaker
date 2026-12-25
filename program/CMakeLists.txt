cmake_minimum_required(VERSION 3.16.3)

project(matchmaker VERSION 4.2.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror -Wextra")
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-dangling-reference")
endif()

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    find_program(ld_gold ld.gold)
    if(NOT "${ld_gold}" STREQUAL "ld_gold-NOTFOUND")
        message(STATUS "found gold linker!")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fuse-ld=gold")
    endif()
endif()

option(ncurses "build the terminal windows, drawn with ncurses" ON)
option(fltk "build the window, drawn with FLTK" ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../matchable/include)

find_package(Threads REQUIRED)


# the code the shell and the driver share
add_library(
    common STATIC
    common/bases.cpp
    common/CompletionStack.cpp
    common/matchmaker.cpp
    common/root.cpp
    common/Setting.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../matchable/src/MatchableMaker.cpp
)
target_include_directories(common PUBLIC common)
target_link_libraries(common PUBLIC Threads::Threads ${CMAKE_DL_LIBS})


# the shell
add_library(shell STATIC shell/completable_shell.cpp)
target_include_directories(shell PUBLIC shell)
target_link_libraries(shell PUBLIC common)


# the driver, which links no interface, carries the engine's source and bakes a library from it. It bakes
# with the toolchain that built it, which it finds again by its name in the root's toolchain folder
include(driver/engine_source.cmake)
get_filename_component(repository ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)
set(importers_src ${repository}/matchmaker/data_reader/importers/src)
add_library(
    driver STATIC
    driver/about.cpp
    driver/bake.cpp
    driver/bake_options.cpp
    driver/engine_source.cpp
    driver/files.cpp
    driver/fill.cpp
    driver/json.cpp
    driver/slots.cpp
    driver/test.cpp
    ${importers_src}/sha256.cpp
    ${engine_source_carried}
)
target_include_directories(driver PUBLIC driver PRIVATE ${importers_src})
target_link_libraries(driver PUBLIC common)
# a slot's file about names the engine this program carries: its version, and the commit the tree is at
# when the program is configured, with a + after it when the tree holds changes then. A tree that is no
# clone names no commit
file(STRINGS ${repository}/matchmaker/workspace_common/CMakeLists.txt engine_project
    REGEX "^project\\(matchmaker VERSION "
)
string(REGEX REPLACE ".*VERSION ([0-9.]+).*" "\\1" engine_version "${engine_project}")
set(engine_commit "")
find_package(Git QUIET)
if(Git_FOUND AND EXISTS ${repository}/.git)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} -C ${repository} rev-parse HEAD
        OUTPUT_VARIABLE engine_commit OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET
    )
    execute_process(
        COMMAND ${GIT_EXECUTABLE} -C ${repository} status --porcelain
        OUTPUT_VARIABLE engine_changes ERROR_QUIET
    )
    if(engine_commit AND engine_changes)
        string(APPEND engine_commit "+")
    endif()
endif()
set_property(
    SOURCE driver/about.cpp APPEND PROPERTY COMPILE_DEFINITIONS
    MM_ENGINE_VERSION="${engine_version}" MM_ENGINE_COMMIT="${engine_commit}"
)
if(MM_TOOLCHAIN)
    get_filename_component(toolchain_name "${MM_TOOLCHAIN}" NAME)
    set_property(
        SOURCE driver/bake.cpp APPEND PROPERTY COMPILE_DEFINITIONS MM_TOOLCHAIN_NAME="${toolchain_name}"
    )
endif()


# the terminal windows
if(ncurses)
    find_package(Curses)
    if(NOT CURSES_FOUND)
        message(FATAL_ERROR "ncurses is not found: install it, or build without it with -Dncurses=OFF")
    endif()

    if(EXISTS /etc/gentoo-release)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -ltinfo")
    endif()

    add_library(
        tui STATIC
        tui/AbstractCompletionDataWindow.cpp
        tui/AbstractListWindow.cpp
        tui/AbstractTab.cpp
        tui/AbstractWindow.cpp
        tui/AccessHelpWindow.cpp
        tui/AntonymWindow.cpp
        tui/AttributeWindow.cpp
        tui/CompletionHelpWindow.cpp
        tui/CompletionTab.cpp
        tui/CompletionTabAgent.cpp
        tui/CompletionWindow.cpp
        tui/FilterWindow.cpp
        tui/IndicatorWindow.cpp
        tui/InputWindow.cpp
        tui/LengthCompletionWindow.cpp
        tui/MatchmakerHelpWindow.cpp
        tui/MatchmakerLocationWindow.cpp
        tui/MatchmakerSelectionWindow.cpp
        tui/MatchmakerTab.cpp
        tui/MatchmakerTabAgent.cpp
        tui/OrdinalSummationWindow.cpp
        tui/SettingsHelpWindow.cpp
        tui/SettingsTab.cpp
        tui/SettingsTabAgent.cpp
        tui/SettingsWindow.cpp
        tui/SynonymWindow.cpp
        tui/TabDescriptionWindow.cpp
        tui/exec_long_task_with_busy_animation.cpp
        tui/run_curses.cpp
    )
    target_include_directories(tui PUBLIC tui ${CURSES_INCLUDE_DIRS})
    target_link_libraries(tui PUBLIC shell ${CURSES_LIBRARIES})

endif()


# the window
if(fltk)
    find_package(FLTK)
    if(NOT FLTK_FOUND)
        message(FATAL_ERROR "FLTK is not found: install it, or build without it with -Dfltk=OFF")
    endif()

    include(CheckCXXSourceCompiles)
    set(fltk_headers_source "")
    foreach(header Fl.H Enumerations.H fl_draw.H Fl_Box.H Fl_Double_Window.H Fl_Shared_Image.H Fl_Widget.H)
        string(APPEND fltk_headers_source "#include <FL/${header}>\n")
    endforeach()
    string(APPEND fltk_headers_source "int main() { return 0; }\n")
    set(CMAKE_REQUIRED_INCLUDES ${FLTK_INCLUDE_DIR})
    set(CMAKE_REQUIRED_QUIET ON)
    check_cxx_source_compiles("${fltk_headers_source}" fltk_headers_compile)
    if(NOT fltk_headers_compile)
        find_package(PkgConfig)
        if(PKG_CONFIG_FOUND)
            pkg_check_modules(cairo QUIET cairo)
        endif()
        if(NOT cairo_FOUND)
            message(FATAL_ERROR "FLTK's headers don't compile alone and pkg-config finds no cairo to add")
        endif()
        list(APPEND CMAKE_REQUIRED_INCLUDES ${cairo_INCLUDE_DIRS})
        check_cxx_source_compiles("${fltk_headers_source}" fltk_headers_compile_with_cairo)
        if(NOT fltk_headers_compile_with_cairo)
            message(FATAL_ERROR "FLTK's headers don't compile, alone or with cairo's include directories")
        endif()
        message(STATUS "FLTK's headers need cairo's: ${cairo_INCLUDE_DIRS}")
        set(fltk_cairo_include_dirs ${cairo_INCLUDE_DIRS})
    endif()
    unset(CMAKE_REQUIRED_INCLUDES)
    unset(CMAKE_REQUIRED_QUIET)

    add_library(
        gui STATIC
        gui/AbstractViewer.cpp
        gui/BookViewer.cpp
        gui/CellViewer.cpp
        gui/Data.cpp
        gui/LocationViewer.cpp
        gui/MainWindow.cpp
        gui/TermViewer.cpp
        gui/window.cpp
    )
    find_package(X11 REQUIRED)
    target_include_directories(gui PUBLIC gui ${FLTK_INCLUDE_DIR} ${fltk_cairo_include_dirs})
    target_link_libraries(gui PUBLIC shell ${FLTK_LIBRARIES} X11::X11)


    set(diggable_images "" CACHE PATH "folder that holds the pictures of the book's image terms")
    if(diggable_images)
        if(NOT IS_DIRECTORY "${diggable_images}")
            message(FATAL_ERROR "diggable_images names no folder: ${diggable_images}")
        endif()
        install(DIRECTORY ${diggable_images}/ DESTINATION share/diggable/images)
    else()
        message(STATUS "no pictures are installed: -Ddiggable_images=<folder> names their folder")
    endif()
endif()


# the program: the shell, with the terminal windows and the window each when built
add_executable(matchmaker main.cpp)
target_link_libraries(matchmaker shell driver)
if(ncurses)
    target_compile_definitions(matchmaker PRIVATE MM_NCURSES)
    target_link_libraries(matchmaker tui)
endif()
if(fltk)
    target_compile_definitions(matchmaker PRIVATE MM_FLTK)
    target_link_libraries(matchmaker gui)
endif()
install(TARGETS matchmaker DESTINATION bin)


# the tests' tools, which the tests start beside the program
add_executable(shared_check test/shared_check.cpp)
target_link_libraries(shared_check shell)
# the driver by itself: the engine's source it carries, and how it writes that source into a folder
add_executable(driver_check test/driver_check.cpp)
target_link_libraries(driver_check driver)
# the reader of a slot's file about by itself
add_executable(about_check test/about_check.cpp)
target_link_libraries(about_check common)
set(test_tools shared_check driver_check about_check)
if(ncurses)
    add_library(partial_library SHARED test/partial_library.c)
    set_target_properties(
        partial_library PROPERTIES
        OUTPUT_NAME matchmaker LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/partial_library
    )
endif()
if(fltk)
    add_executable(gui_check test/gui_check.cpp)
    target_link_libraries(gui_check gui)
    add_executable(x_keys test/x_keys.c)
    target_link_libraries(x_keys X11::X11)
    add_executable(display_kept test/display_kept.c)
    target_link_libraries(display_kept X11::X11)
    list(APPEND test_tools gui_check x_keys display_kept)
endif()


# The root's tests are installed with the program, into <root>/tests: CTestTestfile.cmake, which ctest
# reads there when <root>/bin/matchmaker --test starts it, and the tools the tests start, in a folder
# that holds what this build installs and nothing from an earlier one. The tests that open a base are
# told which: -Dtest_base names a base's folder, as <root>/bases/q, and each such test opens it by its
# name in a root of its own, where that folder is linked into bases
set(test_base "" CACHE PATH "the folder of the base the tests open")
if(test_library)
    message(WARNING
        "-Dtest_library is read no longer: -Dtest_base=<a base's folder>, as <root>/bases/q, names the "
        "base the tests open"
    )
    unset(test_library CACHE)
endif()
find_package(Python3 COMPONENTS Interpreter)
find_program(env_program env)

# from_root(<variable> <path>): the path as CTestTestfile.cmake names it. One that lies in the root is
# named from the root, which that file finds for itself: no file of a root names the place the root was
# made in, and a root that was moved is tested where it lies
function(from_root variable path)
    file(RELATIVE_PATH below_root "${CMAKE_INSTALL_PREFIX}" "${path}")
    if(below_root MATCHES "^\\.\\.(/|$)")
        set(${variable} "${path}" PARENT_SCOPE)
    else()
        set(${variable} "\${root}/${below_root}" PARENT_SCOPE)
    endif()
endfunction()
from_root(build_folder_from_root "${CMAKE_CURRENT_BINARY_DIR}")
set(test_base_from_root "")
if(test_base)
    get_filename_component(test_base "${test_base}" ABSOLUTE)
    from_root(test_base_from_root "${test_base}")
endif()
configure_file(test/CTestTestfile.cmake.in root_tests/CTestTestfile.cmake @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/root_tests/CTestTestfile.cmake DESTINATION tests)
install(CODE "file(REMOVE_RECURSE \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/tests/tools\")")
install(TARGETS ${test_tools} DESTINATION tests/tools)
if(ncurses)
    install(TARGETS partial_library DESTINATION tests/tools/partial_library)
endif()
install(
    PROGRAMS test/bases_check.py test/curses_driver.py test/no_root_check.py test/on_display.sh
        test/run_test.sh test/settings_check.py test/shell_commands.sh test/start_installed_check.py
        test/test_check.py
    DESTINATION tests/tools
)
install(FILES test/shell_help DESTINATION tests/tools)


# The tests that need this source tree are tests of the build folder, which ctest runs there once the
# build is installed: each builds the tree, or holds the driver's source against the tree's. What one
# starts of a build is what that build installed, and each works in a folder of its own in tree_tests
enable_testing()
set(tree_tests ${CMAKE_CURRENT_BINARY_DIR}/tree_tests)
file(MAKE_DIRECTORY ${tree_tests})

# no test of the build folder names a file of it but its own folder in tree_tests: the compiled program
# and the compiled tools are started by no test (start_installed_check.py)
add_test(
    NAME tree_tests_start_installed
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test/start_installed_check.py tree .
)
set_tests_properties(tree_tests_start_installed PROPERTIES TIMEOUT 60)

# a build from an empty folder, with no matchmaker installed and no option given
set(no_base ${tree_tests}/no_base)
add_test(
    NAME builds_with_no_base
    COMMAND sh -c "rm -rf '${no_base}' &&
        '${CMAKE_COMMAND}' -S '${CMAKE_CURRENT_SOURCE_DIR}' -B '${no_base}' -G '${CMAKE_GENERATOR}' \\
            -DCMAKE_BUILD_TYPE=Release &&
        '${CMAKE_COMMAND}' --build '${no_base}' --target shared_check"
)
set_tests_properties(builds_with_no_base PROPERTIES TIMEOUT 600)

# a build with ncurses and FLTK switched off, where neither is found, installed into a root of its own
set(no_drawing ${tree_tests}/no_drawing)
add_test(
    NAME builds_with_ncurses_and_fltk_off
    COMMAND sh -c "rm -rf '${no_drawing}' &&
        '${CMAKE_COMMAND}' -S '${CMAKE_CURRENT_SOURCE_DIR}' -B '${no_drawing}/build' \\
            -G '${CMAKE_GENERATOR}' -DCMAKE_BUILD_TYPE=Release -Dncurses=OFF -Dfltk=OFF \\
            -DCMAKE_DISABLE_FIND_PACKAGE_Curses=ON -DCMAKE_DISABLE_FIND_PACKAGE_FLTK=ON \\
            -DCMAKE_INSTALL_PREFIX='${no_drawing}/root' &&
        '${CMAKE_COMMAND}' --build '${no_drawing}/build' &&
        '${CMAKE_COMMAND}' --install '${no_drawing}/build' &&
        '${no_drawing}/root/bin/matchmaker' -n -c zzzzzz | grep -q 'zzzzzz'"
)
set_tests_properties(builds_with_ncurses_and_fltk_off PROPERTIES TIMEOUT 600)

# a drawing library switched on and not found stops the configure with a line that names its switch
foreach(drawing ncurses fltk)
    if(drawing STREQUAL "ncurses")
        set(package Curses)
    else()
        set(package FLTK)
    endif()
    set(not_found ${tree_tests}/${drawing}_not_found)
    add_test(
        NAME ${drawing}_not_found_stops
        COMMAND sh -c "rm -rf '${not_found}' &&
            ! '${CMAKE_COMMAND}' -S '${CMAKE_CURRENT_SOURCE_DIR}' -B '${not_found}' \\
                -G '${CMAKE_GENERATOR}' -DCMAKE_DISABLE_FIND_PACKAGE_${package}=ON \\
                > '${not_found}.log' 2>&1 &&
            grep -q -- '-D${drawing}=OFF' '${not_found}.log'"
    )
    set_tests_properties(${drawing}_not_found_stops PROPERTIES TIMEOUT 300)
endforeach()

# the driver by itself, as this build installed it: the engine's source it carries, held against this
# tree's, and how it writes that source into a folder
set(installed_driver_check ${CMAKE_INSTALL_PREFIX}/tests/tools/driver_check)
foreach(scenario whole again changed refuses removed)
    add_test(
        NAME engine_source_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test/engine_source_check.py
            ${installed_driver_check} ${CMAKE_CURRENT_SOURCE_DIR}/..
            ${tree_tests}/engine_source_${scenario} ${scenario}
    )
    set_tests_properties(engine_source_${scenario} PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
endforeach()

# a build takes the engine's source in anew: a file changed, removed or added in the repository is so in
# what the next build's driver writes
add_test(
    NAME engine_source_follows
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test/engine_source_follows_check.py
        ${CMAKE_COMMAND} ${CMAKE_GENERATOR} ${installed_driver_check} ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${tree_tests}/engine_source_follows
)
set_tests_properties(engine_source_follows PROPERTIES TIMEOUT 600)

# the repository's build_and_install.py builds this program into a root. A folder in a -D is read from
# where the script is started, as cmake reads it, and so is a relative root; the pictures are installed
# into the root. The script builds with this build's compiler: the toolchain, linked into the root under
# the name build_toolchain.py prints, or with -S the system's
if(fltk)
    set(scripts "'${Python3_EXECUTABLE}' '${CMAKE_CURRENT_SOURCE_DIR}/../scripts")
    set(build_script "${scripts}/build_and_install.py'")
    if(MM_TOOLCHAIN)
        set(root_compiler
            "mkdir root root/toolchain &&
            ln -s '${MM_TOOLCHAIN}' \"$(${scripts}/build_toolchain.py' -p --root=root)\""
        )
    else()
        set(root_compiler true)
        string(APPEND build_script " -S")
    endif()
    set(script_pictures ${tree_tests}/script_pictures)
    add_test(
        NAME build_script_installs_the_pictures
        COMMAND sh -c "rm -rf '${script_pictures}' && mkdir -p '${script_pictures}/given' &&
            echo picture > '${script_pictures}/given/one' && cd '${script_pictures}' && ${root_compiler} &&
            ${build_script} --root=root -Dncurses=OFF -Ddiggable_images=given &&
            cmp given/one root/share/diggable/images/one && test -x root/bin/matchmaker"
    )
    set_tests_properties(build_script_installs_the_pictures PROPERTIES TIMEOUT 600)
endif()
