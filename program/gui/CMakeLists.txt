cmake_minimum_required(VERSION 3.16.3)

project(diggable VERSION 17.17.17)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror -Wextra")

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    find_program(ld_gold ld.gold)
    if(NOT "${ld_gold}" STREQUAL "ld_gold-NOTFOUND")
        message(STATUS "found gold linker!")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fuse-ld=gold")
    endif()
endif()

find_package(FLTK REQUIRED)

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


find_package(Threads REQUIRED)

include_directories(
    ${FLTK_INCLUDE_DIR}
    ${fltk_cairo_include_dirs}
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../common
    ${CMAKE_CURRENT_SOURCE_DIR}/../../matchable/include
)

set(
    window_srcs
    AbstractViewer.cpp
    AbstractViewer.h
    CellViewer.cpp
    CellViewer.h
    BookViewer.cpp
    BookViewer.h
    Data.cpp
    Data.h
    LocationViewer.cpp
    LocationViewer.h
    Settings.h
    TermViewer.cpp
    TermViewer.h
    ../common/CompletionStack.cpp
    MainWindow.cpp
    MainWindow.h
    ../common/matchmaker.cpp
)
add_library(window OBJECT ${window_srcs})

add_executable(diggable diggable.cpp $<TARGET_OBJECTS:window>)
target_link_libraries(diggable Threads::Threads ${FLTK_LIBRARIES} stdc++fs ${CMAKE_DL_LIBS})

install(TARGETS diggable DESTINATION bin)

file(MAKE_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/${CMAKE_PROJECT_NAME})

set(diggable_images "" CACHE PATH "folder that holds the pictures of the book's image terms")
if(diggable_images)
    if(NOT IS_DIRECTORY "${diggable_images}")
        message(FATAL_ERROR "diggable_images names no folder: ${diggable_images}")
    endif()
    install(
        DIRECTORY
        ${diggable_images}/
        DESTINATION share/${CMAKE_PROJECT_NAME}/images
    )
else()
    message(STATUS "no pictures are installed: -Ddiggable_images=<folder> names their folder")
endif()


enable_testing()

set(installed_library ${CMAKE_CURRENT_SOURCE_DIR}/../../matchmaker/install/lib/matchmaker/libmatchmaker.so)
if(NOT EXISTS ${installed_library})
    set(installed_library "")
endif()
set(test_library "${installed_library}" CACHE FILEPATH "the libmatchmaker.so the tests load")

# each test that needs a display starts one of its own, one test at a time
set(on_display ${CMAKE_CURRENT_SOURCE_DIR}/../test/on_display.sh)

add_test(NAME starts_with_no_base COMMAND ${on_display} stays $<TARGET_FILE:diggable>)
set_tests_properties(starts_with_no_base PROPERTIES TIMEOUT 120 SKIP_RETURN_CODE 77 RESOURCE_LOCK display)

add_executable(gui_check ../test/gui_check.cpp $<TARGET_OBJECTS:window>)
target_link_libraries(gui_check Threads::Threads ${FLTK_LIBRARIES} stdc++fs ${CMAKE_DL_LIBS})

if(test_library)
    add_test(
        NAME starts_with_library
        COMMAND ${on_display} stays $<TARGET_FILE:diggable> -l ${test_library}
    )
    set_tests_properties(starts_with_library PROPERTIES
        TIMEOUT 120 SKIP_RETURN_CODE 77 RESOURCE_LOCK display
    )

    add_test(
        NAME window_follows_library
        COMMAND ${on_display} run $<TARGET_FILE:gui_check> ${test_library}
    )
    set_tests_properties(window_follows_library PROPERTIES
        TIMEOUT 300 SKIP_RETURN_CODE 77 RESOURCE_LOCK display PASS_REGULAR_EXPRESSION "(^|\n)0 problems\n$"
    )
endif()
