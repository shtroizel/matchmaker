cmake_minimum_required(VERSION 3.16.3)

project(data_reader_stage_1)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror -Wextra")
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-dangling-reference")
endif()

string(REPLACE "/" ";" matchmaker_DIR_split ${matchmaker_DIR})
list(LENGTH matchmaker_DIR_split split_len)
if ("${split_len}" LESS "2")
    message(FATAL_ERROR "Failed to parse matchmaker_DIR ('${matchmaker_DIR}')")
endif()
math(EXPR second_to_last_index "${split_len} - 2")
list(GET matchmaker_DIR_split ${second_to_last_index} matchmaker_folder_name)
if ("${matchmaker_folder_name}" STREQUAL "matchmaker_q")
    add_definitions(-DQ_ONLY)
endif()

message(STATUS "matchable_DIR: ${matchable_DIR}")
find_package(matchable 15.1.0 REQUIRED)
include_directories(
    ${matchable_DIR}/../../../include
    ${PROJECT_SOURCE_DIR}/../common
    ${PROJECT_SOURCE_DIR}/../importers/src
    ${PROJECT_SOURCE_DIR}/../stage_0/include
)

get_filename_component(rpath_dir "${matchmaker_DIR}/.." REALPATH)
set(CMAKE_INSTALL_RPATH "${rpath_dir}")
find_package(matchmaker 4.1.0 REQUIRED)

find_package(Threads REQUIRED)


##### install extracted data #####
file(MAKE_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/Crumbs)
add_custom_target(ex_Crumbs ALL)
add_custom_command(
    TARGET ex_Crumbs
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E tar xvf ${PROJECT_SOURCE_DIR}/../data/Crumbs/Crumbs.tar.gz
    WORKING_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/Crumbs
    COMMENT "Unpacking crumbs..."
    VERBATIM
)

set(
    srcs
    src/${CMAKE_PROJECT_NAME}.cpp
    src/discover_book_vocabulary.cpp
    src/read_links.cpp
    src/fill_reflections.cpp
    src/calculate_longest_words.cpp
    src/discover_embedded_words.cpp
    src/generate_ordinal_summation_header.cpp
    src/read_crumbs.cpp
    src/create_books.cpp
    src/record_word_locations.cpp
    src/write_relations.cpp
    src/SerialTask.cpp

    # the loader of the datasets the reader takes its links from
    ../importers/src/dataset.cpp
)

add_executable(${CMAKE_PROJECT_NAME} ${srcs})
target_link_libraries(${CMAKE_PROJECT_NAME} matchmaker matchablemaker_static stdc++fs Threads::Threads)
add_dependencies(${CMAKE_PROJECT_NAME} ex_Crumbs)
install(TARGETS ${CMAKE_PROJECT_NAME} DESTINATION bin)
