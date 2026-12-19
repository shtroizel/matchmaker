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

if(matchmaker_DL STREQUAL "ON")
    add_definitions(-DMM_DYNAMIC_LOADING)
else()
    get_filename_component(rpath_dir "${matchmaker_DIR}/.." REALPATH)
    get_filename_component(matchmaker_name "${matchmaker_DIR}/.." REALPATH)
    get_filename_component(matchmaker_name "${matchmaker_name}" NAME)
    set(
        CMAKE_INSTALL_RPATH
        "$ORIGIN/../lib/${matchmaker_name}"
        "${rpath_dir}"
    )
    find_package(matchmaker 4.0.0 REQUIRED)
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
)

set(
    diggable_srcs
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
    diggable.cpp
    ../common/matchmaker.cpp
)


add_executable(diggable ${diggable_srcs})
target_link_libraries(diggable Threads::Threads ${FLTK_LIBRARIES} stdc++fs)

if(matchmaker_DL STREQUAL "ON")
    target_link_libraries(diggable dl)
else()
    target_link_libraries(diggable matchmaker)
endif()

target_include_directories(
    diggable
    PRIVATE
    include
    matchable/include
)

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
