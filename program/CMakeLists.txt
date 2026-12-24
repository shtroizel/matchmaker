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


# the root's tests are installed with the program, into <root>/tests: the list ctest reads there, which
# <root>/bin/matchmaker --test starts it on, and the tools the tests start, in a folder that holds what
# this build installs and nothing from an earlier one
find_package(Python3 COMPONENTS Interpreter)
configure_file(test/CTestTestfile.cmake.in root_tests/CTestTestfile.cmake @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/root_tests/CTestTestfile.cmake DESTINATION tests)
install(CODE "file(REMOVE_RECURSE \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/tests/tools\")")
install(PROGRAMS test/run_test.sh test/test_check.py DESTINATION tests/tools)


enable_testing()

# a library is installed into a slot of its base, in a root, so the tests are told which one to load
set(test_library "" CACHE FILEPATH "the libmatchmaker.so the tests load")
set(library_args -l ${test_library})
string(REPLACE ";" " " library_args_sh "${library_args}")

add_executable(shared_check test/shared_check.cpp)
target_link_libraries(shared_check shell)

if(test_library)
    add_test(NAME shared COMMAND shared_check ${test_library})
    set_tests_properties(shared PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "^0 problems\n$")

    add_test(NAME shell_commands COMMAND matchmaker ${library_args} -n -c ":len" -c "!zzzzzz" -c "zzzzzz")
    set_tests_properties(shell_commands PROPERTIES TIMEOUT 60 PASS_REGULAR_EXPRESSION "\\$ zzzzzz")

    add_test(NAME shell_no_timing COMMAND matchmaker ${library_args} -n -c "zzzzzz")
    set_tests_properties(shell_no_timing PROPERTIES TIMEOUT 60 FAIL_REGULAR_EXPRESSION "seconds")

    add_test(NAME shell_timing_ns COMMAND matchmaker ${library_args} -c "!zzzzzz" -c ":it 0 1" -c "zzzzzz")
    set_tests_properties(shell_timing_ns PROPERTIES TIMEOUT 60 PASS_REGULAR_EXPRESSION "nanoseconds"
        FAIL_REGULAR_EXPRESSION "microseconds")

    add_test(
        NAME shell_stdin_eof
        COMMAND sh -c "printf 'zzzzzz\\n' | \"$<TARGET_FILE:matchmaker>\" ${library_args_sh} -n -s"
    )
    set_tests_properties(shell_stdin_eof PROPERTIES TIMEOUT 60 PASS_REGULAR_EXPRESSION "\\$ zzzzzz")

    add_test(
        NAME shell_quit
        COMMAND sh -c "printf ':q\\nzzzzzz\\n' | \"$<TARGET_FILE:matchmaker>\" ${library_args_sh} -n -s"
    )
    set_tests_properties(shell_quit PROPERTIES TIMEOUT 60 FAIL_REGULAR_EXPRESSION "\\$ zzzzzz")

    add_test(NAME bad_option COMMAND matchmaker --bogus)
    set_tests_properties(bad_option PROPERTIES TIMEOUT 60 WILL_FAIL TRUE)

    # with no display and no terminal, the shell reads its commands from stdin
    add_test(
        NAME no_display_no_terminal_reads_commands
        COMMAND env -u DISPLAY
            sh -c "printf 'zzzzzz\\n' | \"$<TARGET_FILE:matchmaker>\" ${library_args_sh} -n"
    )
    set_tests_properties(no_display_no_terminal_reads_commands PROPERTIES
        TIMEOUT 60 PASS_REGULAR_EXPRESSION "\\$ zzzzzz"
    )

    add_test(
        NAME shell_each_command
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/test/shell_commands.sh $<TARGET_FILE:matchmaker> ${test_library}
    )
    set_tests_properties(shell_each_command PROPERTIES TIMEOUT 300)

    foreach(it :it :itl)
        add_test(NAME shell_${it}_overflow COMMAND matchmaker ${library_args} -n -c "${it} 1 2147483647")
        set_tests_properties(
            shell_${it}_overflow PROPERTIES
            TIMEOUT 300 PASS_REGULAR_EXPRESSION "\\[ *1\\]" FAIL_REGULAR_EXPRESSION "runtime error"
        )

        add_test(NAME shell_${it}_negative COMMAND matchmaker ${library_args} -n -c "${it} -2 3")
        set_tests_properties(
            shell_${it}_negative PROPERTIES
            TIMEOUT 60 PASS_REGULAR_EXPRESSION "\\[ *0\\]" FAIL_REGULAR_EXPRESSION "\\[ *-[0-9]"
        )
    endforeach()
endif()

# a build from an empty folder, with no matchmaker installed and no option given
set(no_base ${CMAKE_CURRENT_BINARY_DIR}/no_base)
add_test(
    NAME builds_with_no_base
    COMMAND sh -c "rm -rf '${no_base}' &&
        '${CMAKE_COMMAND}' -S '${CMAKE_CURRENT_SOURCE_DIR}' -B '${no_base}' -G '${CMAKE_GENERATOR}' \\
            -DCMAKE_BUILD_TYPE=Release &&
        '${CMAKE_COMMAND}' --build '${no_base}' --target shared_check"
)
set_tests_properties(builds_with_no_base PROPERTIES TIMEOUT 600)

# a build with ncurses and FLTK switched off, where neither is found
set(no_drawing ${CMAKE_CURRENT_BINARY_DIR}/no_drawing)
add_test(
    NAME builds_with_ncurses_and_fltk_off
    COMMAND sh -c "rm -rf '${no_drawing}' &&
        '${CMAKE_COMMAND}' -S '${CMAKE_CURRENT_SOURCE_DIR}' -B '${no_drawing}' -G '${CMAKE_GENERATOR}' \\
            -DCMAKE_BUILD_TYPE=Release -Dncurses=OFF -Dfltk=OFF \\
            -DCMAKE_DISABLE_FIND_PACKAGE_Curses=ON -DCMAKE_DISABLE_FIND_PACKAGE_FLTK=ON &&
        '${CMAKE_COMMAND}' --build '${no_drawing}' &&
        '${no_drawing}/matchmaker' -n -c zzzzzz | grep -q 'zzzzzz'"
)
set_tests_properties(builds_with_ncurses_and_fltk_off PROPERTIES TIMEOUT 600)

# a drawing library switched on and not found stops the configure with a line that names its switch
foreach(drawing ncurses fltk)
    if(drawing STREQUAL "ncurses")
        set(package Curses)
    else()
        set(package FLTK)
    endif()
    set(not_found ${CMAKE_CURRENT_BINARY_DIR}/${drawing}_not_found)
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

find_package(Python3 COMPONENTS Interpreter)

# the driver by itself: the engine's source it carries, and how it writes that source into a folder
add_executable(driver_check test/driver_check.cpp)
target_link_libraries(driver_check driver)
foreach(scenario whole again changed refuses removed)
    add_test(
        NAME engine_source_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test/engine_source_check.py
            $<TARGET_FILE:driver_check> ${CMAKE_CURRENT_SOURCE_DIR}/..
            ${CMAKE_CURRENT_BINARY_DIR}/engine_source_${scenario} ${scenario}
    )
    set_tests_properties(engine_source_${scenario} PROPERTIES TIMEOUT 60 SKIP_RETURN_CODE 77)
endforeach()

# a build takes the engine's source in anew: a file changed, removed or added in the repository is so in
# what the next build's driver writes
add_test(
    NAME engine_source_follows
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test/engine_source_follows_check.py
        ${CMAKE_COMMAND} ${CMAKE_GENERATOR} $<TARGET_FILE:driver_check> ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${CMAKE_CURRENT_BINARY_DIR}/engine_source_follows
)
set_tests_properties(engine_source_follows PROPERTIES TIMEOUT 600)

# each test that needs a display starts one of its own, one test at a time
set(on_display ${CMAKE_CURRENT_SOURCE_DIR}/test/on_display.sh)
set(curses_driver ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test/curses_driver.py)
if(fltk)
    set(display_run ${on_display} run)
endif()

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
    set(script_pictures ${CMAKE_CURRENT_BINARY_DIR}/script_pictures)
    add_test(
        NAME build_script_installs_the_pictures
        COMMAND sh -c "rm -rf '${script_pictures}' && mkdir -p '${script_pictures}/given' &&
            echo picture > '${script_pictures}/given/one' && cd '${script_pictures}' && ${root_compiler} &&
            ${build_script} --root=root -Dncurses=OFF -Ddiggable_images=given &&
            cmp given/one root/share/diggable/images/one && test -x root/bin/matchmaker"
    )
    set_tests_properties(build_script_installs_the_pictures PROPERTIES TIMEOUT 600)
endif()

add_test(
    NAME tui_only_and_shell_only
    COMMAND sh -c "out=$('$<TARGET_FILE:matchmaker>' --tui-only --shell-only 2>&1); rc=$?; echo \"$out\";
        test $rc -ne 0 && echo \"$out\" | grep -q -- 'choose one'"
)
set_tests_properties(tui_only_and_shell_only PROPERTIES TIMEOUT 60)

# an option that takes a value, given none, is an invalid argument
add_test(
    NAME option_without_its_value
    COMMAND sh -c "out=$('$<TARGET_FILE:matchmaker>' -n -l 2>&1); rc=$?; echo \"$out\";
        test $rc -ne 0 && echo \"$out\" | grep -q -- 'invalid argument: -l'"
)
set_tests_properties(option_without_its_value PROPERTIES TIMEOUT 60)

# -h lists each option in order, with the value it takes and its line, and --tui-only only where the
# terminal windows are built
set(usage_options
    "-c <command>    run a shell command and exit (repeat to run several)"
    "-s              start in the shell, reading commands from stdin"
    "-n              leave timing out of shell output"
    "-l <library>    load a matchmaker library at startup"
)
if(ncurses)
    list(APPEND usage_options "--tui-only      the terminal windows and the shell, without the window")
endif()
list(APPEND usage_options "--shell-only    the shell alone" "-h              print this message")
set(usage_expected "")
foreach(line IN LISTS usage_options)
    string(APPEND usage_expected " '    ${line}'")
endforeach()
add_test(
    NAME usage_lists_each_option
    COMMAND sh -c "options=$('$<TARGET_FILE:matchmaker>' -h | awk '/^keys to switch/ { f = 0 } f { print }
            /^        the shell, reading commands from stdin$/ { f = 1 }'); echo \"$options\";
        test \"$options\" = \"$(printf '%s\\n'${usage_expected})\""
)
set_tests_properties(usage_lists_each_option PROPERTIES TIMEOUT 60)

# --tui-only stops at its start when it can't run, with a line that says why
if(ncurses)
    set(tui_only_stop "needs a terminal")
else()
    set(tui_only_stop "built with -Dncurses=OFF")
endif()
add_test(
    NAME tui_only_stops_without_a_terminal
    COMMAND sh -c "out=$('$<TARGET_FILE:matchmaker>' --tui-only < /dev/null 2>&1); rc=$?; echo \"$out\";
        test $rc -ne 0 && echo \"$out\" | grep -q -- '${tui_only_stop}'"
)
set_tests_properties(tui_only_stops_without_a_terminal PROPERTIES TIMEOUT 60)

# the shell's help lists each command in order, and no :go where nothing can open; a second :help puts
# the help away
add_test(
    NAME shell_help_lists_each_command
    COMMAND env -u DISPLAY sh -c "printf ':help\\n:help\\n:q\\n' | '$<TARGET_FILE:matchmaker>' -n -s |
        grep '^{ ' | cmp - '${CMAKE_CURRENT_SOURCE_DIR}/test/shell_help'"
)
set_tests_properties(shell_help_lists_each_command PROPERTIES TIMEOUT 60)

# the shell says so when :go names an interface that can't open in this run, and with no name, a name
# it doesn't know or the shell's own, that nothing can open
add_test(
    NAME shell_go_books_not_in_run
    COMMAND env -u DISPLAY sh -c "printf ':go books\\n' | \"$<TARGET_FILE:matchmaker>\" -n -s"
)
set_tests_properties(shell_go_books_not_in_run PROPERTIES
    TIMEOUT 60 PASS_REGULAR_EXPRESSION "books is not in this run"
)
add_test(
    NAME shell_go_nothing_to_open
    COMMAND env -u DISPLAY sh -c "test $(printf ':go\\n:go nowhere\\n:go shell\\n' |
        '$<TARGET_FILE:matchmaker>' -n -s | grep -c 'nothing to open in this run') -eq 3"
)
set_tests_properties(shell_go_nothing_to_open PROPERTIES TIMEOUT 60)

if(ncurses)
    add_test(
        NAME curses_shell_only
        COMMAND ${curses_driver} $<TARGET_FILE:matchmaker> --shell-only --
            "wait:enter :help" "text::go words" key:RET "wait:words is not in this run" text::q key:RET
    )
    set_tests_properties(curses_shell_only PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)
endif()

if(ncurses AND test_library)
    # with no display, a terminal gets the terminal windows
    find_program(env_program env)
    add_test(
        NAME curses_without_a_display
        COMMAND ${curses_driver} ${env_program} -u DISPLAY $<TARGET_FILE:matchmaker> ${library_args} --
            "wait:Completion \\(" key:ESC
    )
    set_tests_properties(curses_without_a_display PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)

    # :go with no name, or a name it doesn't know, lists what can open: on a terminal with no display,
    # words alone
    add_test(
        NAME curses_go_lists
        COMMAND ${curses_driver} ${env_program} -u DISPLAY $<TARGET_FILE:matchmaker> ${library_args} -s --
            "wait:enter :help" text::go key:RET "wait:takes one of: words$"
            "text::go nowhere" key:RET "wait:takes one of: words$" text::q key:RET
    )
    set_tests_properties(curses_go_lists PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)

    # the shell's help has a line for each interface :go can open: on a terminal with no display, words
    add_test(
        NAME curses_help_lists_go
        COMMAND ${curses_driver} ${env_program} -u DISPLAY $<TARGET_FILE:matchmaker> ${library_args} -s --
            "wait:enter :help" text::help key:RET
            "wait:^\\{ use  :go words {18}to go to the terminal windows {15}\\}$"
            "expect:*:^\\{ use  :p <b> <ch> <p> <w> {8}show a word's parent and index within parent\\}$"
            text::q key:RET
    )
    set_tests_properties(curses_help_lists_go PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)

    add_test(
        NAME curses_delete_from_other_window
        COMMAND ${curses_driver} $<TARGET_FILE:matchmaker> ${library_args} --tui-only --
            "wait:Completion \\(" text:q key:DOWN key:DOWN key:DOWN remember:4
            key:RET key:RIGHT key:DEL same:4 key:ESC
    )
    set_tests_properties(curses_delete_from_other_window PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)

    add_test(
        NAME curses_filter_busy_animation
        COMMAND ${curses_driver} $<TARGET_FILE:matchmaker> ${library_args} --tui-only --
            "wait:Completion \\(" text:q key:F5 key:F5 "wait:Completion \\(" key:ESC
    )
    set_tests_properties(curses_filter_busy_animation PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)

    add_test(
        NAME curses_borders_disabled
        COMMAND ${curses_driver} $<TARGET_FILE:matchmaker> ${library_args} --tui-only borders_disabled --
            "wait:Completion \\(" "expect:*:^ +> Completion \\(" key:ESC
    )
    set_tests_properties(curses_borders_disabled PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)

    # F2 goes to the shell and F5 toggles the filter; F1 does nothing, nor do F3, since the terminal
    # windows are open, and F4, since --tui-only leaves the window out even where a display answers.
    # Back from the shell, the search holds what it held
    add_test(
        NAME curses_f_keys
        COMMAND ${display_run} ${curses_driver} $<TARGET_FILE:matchmaker> ${library_args} --tui-only --
            "wait:Completion \\(" key:F3 key:F4 key:F1 key:F5 "wait:Filter" key:F5
            "text:\\$" "wait:completion +.[$] "
            key:F2 "wait:enter :help" text::len key:RET "wait:letter terms begin"
            "text::go words" key:RET text:1 "wait:completion +.[$]1 " key:ESC
    )
    set_tests_properties(curses_f_keys PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77 RESOURCE_LOCK display)

    add_test(
        NAME curses_shell_round_trip
        COMMAND ${curses_driver} $<TARGET_FILE:matchmaker> ${library_args} --tui-only -s --
            "wait:enter :help" "text::go words" key:RET "wait:Completion \\("
            text:$ "wait:enter :help" "text::go words" key:RET "wait:Completion \\("
            text:$ "wait:enter :help" text::q key:RET
    )
    set_tests_properties(curses_shell_round_trip PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)

    # a key after '\' is input, even one the program takes; '\\' leaves no '\' waiting, and a key that
    # types nothing drops it
    add_test(
        NAME curses_escape
        COMMAND ${curses_driver} $<TARGET_FILE:matchmaker> ${library_args} --tui-only --
            "wait:Completion \\(" "text:\\$" "wait:completion +.[$] " key:BACKSPACE
            "text:\\," "wait:completion +., " key:BACKSPACE
            "text:\\\\$" "wait:enter :help" "text::go words" key:RET "wait:Completion \\("
            "text:\\" key:DOWN text:, "wait:enter shell mode" text:, key:ESC
    )
    set_tests_properties(curses_escape PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)

    get_filename_component(test_library_dir "${test_library}" DIRECTORY)
    set(libs ${CMAKE_CURRENT_BINARY_DIR}/test_library)
    add_test(
        NAME curses_book_after_failed_load
        COMMAND ${curses_driver} $<TARGET_FILE:matchmaker> --tui-only --
            "sh:rm -rf ${libs} && mkdir ${libs} && ln -s ${test_library_dir}/*.so ${libs}/"
            "wait:search location" text:${libs} key:TAB wait:libmatchmaker.so key:RET "wait:Completion \\("
            "sh:ln -sf /dev/null ${libs}/libmatchmaker.so"
            key:SHIFT_LEFT key:SHIFT_LEFT "wait:search location" key:RET
            text:$ "wait:enter :help" "text::book 0" key:RET "wait:Reading book" text::q key:RET
    )
    set_tests_properties(curses_book_after_failed_load PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)
endif()

if(ncurses)
    add_library(partial_library SHARED test/partial_library.c)
    set_target_properties(
        partial_library PROPERTIES
        OUTPUT_NAME matchmaker LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/partial_library
    )
    add_test(
        NAME curses_partial_library_unloads
        COMMAND ${curses_driver} $<TARGET_FILE:matchmaker> --tui-only --
            "wait:search location" text:${CMAKE_CURRENT_BINARY_DIR}/partial_library key:TAB
            wait:libmatchmaker.so key:RET
            text:$ "wait:enter :help" "expect:*:matchmaker \\(0\\)" text::q key:RET
    )
    set_tests_properties(curses_partial_library_unloads PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)
endif()

if(fltk)

    add_test(NAME starts_with_no_base COMMAND ${on_display} stays $<TARGET_FILE:matchmaker>)
    set_tests_properties(starts_with_no_base PROPERTIES
        TIMEOUT 120 SKIP_RETURN_CODE 77 RESOURCE_LOCK display
    )

    add_executable(gui_check test/gui_check.cpp)
    target_link_libraries(gui_check gui)

    add_executable(x_keys test/x_keys.c)
    target_link_libraries(x_keys X11::X11)

    # the display's server stays as it is when its last client leaves. One that resets then drops a client
    # that connects in that moment, as the program does once it has asked whether a display answers
    add_executable(display_kept test/display_kept.c)
    target_link_libraries(display_kept X11::X11)
    add_test(NAME display_kept_between_clients COMMAND ${on_display} run $<TARGET_FILE:display_kept>)
    set_tests_properties(display_kept_between_clients PROPERTIES
        TIMEOUT 60 SKIP_RETURN_CODE 77 RESOURCE_LOCK display
    )

    # with no terminal, F2, $ and F3 in the window do nothing, and closing the window quits
    add_test(
        NAME window_without_a_terminal
        COMMAND ${on_display} run sh -c "'$<TARGET_FILE:matchmaker>' < /dev/null > /dev/null 2>&1 &
            '$<TARGET_FILE:x_keys>' 'dig deeper' F2 dollar F3 && sleep 1 &&
            '$<TARGET_FILE:x_keys>' 'dig deeper' close && wait $!"
    )
    set_tests_properties(window_without_a_terminal PROPERTIES
        TIMEOUT 120 SKIP_RETURN_CODE 77 RESOURCE_LOCK display
    )

    if(ncurses AND test_library)
        # the window, the terminal windows and the shell, each opened from another in one run, until
        # closing the window quits
        add_test(
            NAME switch_between_interfaces
            COMMAND ${on_display} run ${curses_driver} $<TARGET_FILE:matchmaker> ${library_args} -s --
                "wait:enter :help" "text::go books" key:RET
                "sh:'$<TARGET_FILE:x_keys>' 'dig deeper' F3" "wait:Completion \\("
                key:F4 "sh:'$<TARGET_FILE:x_keys>' 'dig deeper' F2"
                text::len key:RET "wait:letter terms begin"
                "text::go books" key:RET "sh:'$<TARGET_FILE:x_keys>' 'dig deeper' dollar"
                text::books key:RET "wait:number of books"
                "text::go books" key:RET "sh:'$<TARGET_FILE:x_keys>' 'dig deeper' close"
        )
        set_tests_properties(switch_between_interfaces PROPERTIES
            TIMEOUT 300 SKIP_RETURN_CODE 77 RESOURCE_LOCK display
        )
    endif()

    if(test_library)
        # -s starts the shell where the window would open
        add_test(
            NAME shell_first_with_a_display
            COMMAND ${on_display} run
                sh -c "printf 'zzzzzz\\n' | \"$<TARGET_FILE:matchmaker>\" ${library_args_sh} -n -s"
        )
        set_tests_properties(shell_first_with_a_display PROPERTIES
            TIMEOUT 60 SKIP_RETURN_CODE 77 RESOURCE_LOCK display PASS_REGULAR_EXPRESSION "\\$ zzzzzz"
        )

        add_test(
            NAME starts_with_library
            COMMAND ${on_display} stays $<TARGET_FILE:matchmaker> -l ${test_library}
        )
        set_tests_properties(starts_with_library PROPERTIES
            TIMEOUT 120 SKIP_RETURN_CODE 77 RESOURCE_LOCK display
        )

        add_test(
            NAME window_follows_library
            COMMAND ${on_display} run $<TARGET_FILE:gui_check> ${test_library}
        )
        set_tests_properties(window_follows_library PROPERTIES
            TIMEOUT 300 SKIP_RETURN_CODE 77 RESOURCE_LOCK display
            PASS_REGULAR_EXPRESSION "(^|\n)0 problems\n$"
        )
    endif()
endif()

# the interface open at exit is saved in the settings file of the program's root, the folder above its
# bin, and opened at the next start with no option; each scenario runs a copy of the program in a root of
# its own
if(test_library)
    set(settings_scenarios batch_saves_nothing outside_bin unreadable_settings)
    if(ncurses OR fltk)
        list(APPEND settings_scenarios shell_restored)
    endif()
    if(ncurses)
        list(APPEND settings_scenarios switch_saved)
    endif()
    if(fltk)
        list(APPEND settings_scenarios books_saved)
        set(settings_x_keys $<TARGET_FILE:x_keys>)
    else()
        set(settings_x_keys -)
    endif()
    if(ncurses AND fltk)
        list(APPEND settings_scenarios words_restored window_first)
    endif()
    set(settings_ncurses 0)
    set(settings_fltk 0)
    if(ncurses)
        set(settings_ncurses 1)
    endif()
    if(fltk)
        set(settings_fltk 1)
    endif()
    foreach(scenario ${settings_scenarios})
        add_test(
            NAME settings_${scenario}
            COMMAND ${display_run} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test/settings_check.py
                ${scenario} ${CMAKE_CURRENT_BINARY_DIR}/settings_roots
                ${CMAKE_CURRENT_SOURCE_DIR}/test/curses_driver.py ${settings_x_keys}
                ${settings_ncurses} ${settings_fltk} $<TARGET_FILE:matchmaker> ${library_args}
        )
        set_tests_properties(settings_${scenario} PROPERTIES
            TIMEOUT 900 SKIP_RETURN_CODE 77 RESOURCE_LOCK display
        )
    endforeach()
endif()
