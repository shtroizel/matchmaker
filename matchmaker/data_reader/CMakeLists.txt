cmake_minimum_required(VERSION 3.16.3)

project(data_reader)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror -Wextra")
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-dangling-reference")
endif()

find_package(matchable 15.1.0 REQUIRED)
find_package(Threads REQUIRED)
# the repository's headers ahead of the install matchable is in, which holds the matchmaker headers of an
# earlier build once that build has installed
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/common
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${matchable_DIR}/../../../include
)

##### the data, unpacked #####
# DATA names the folder that holds the data, as its origin has it. Each archive in it is unpacked into the
# install, in the folder it lies in there, and every other file is installed to its place beside what
# the archives hold. The archives are found again at each configure, so a new source needs no line here.
# A name that begins with a dot is no data: a fill leaves one behind when it is stopped
set(DATA ${CMAKE_CURRENT_SOURCE_DIR}/data CACHE PATH "the folder that holds the data")
if (NOT IS_DIRECTORY ${DATA})
    message(FATAL_ERROR "DATA must name the folder that holds the data: no folder at ${DATA}")
endif()
set(data_installed share/matchmaker/${CMAKE_PROJECT_NAME}/data)
file(GLOB_RECURSE archives RELATIVE ${DATA} CONFIGURE_DEPENDS ${DATA}/*.zip ${DATA}/*.tar.gz)
list(FILTER archives EXCLUDE REGEX "(^|/)[.]")
add_custom_target(unpack_data ALL)
foreach(archive ${archives})
    get_filename_component(folder ${archive} DIRECTORY)
    file(MAKE_DIRECTORY ${CMAKE_INSTALL_PREFIX}/${data_installed}/${folder})
    add_custom_command(
        TARGET unpack_data
        POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E tar xvf ${DATA}/${archive}
        WORKING_DIRECTORY ${CMAKE_INSTALL_PREFIX}/${data_installed}/${folder}
        COMMENT "Unpacking ${archive}..."
        VERBATIM
    )
endforeach()
install(
    DIRECTORY ${DATA}/ DESTINATION ${data_installed}
    PATTERN "*.zip" EXCLUDE
    PATTERN "*.tar.gz" EXCLUDE
    PATTERN ".*" EXCLUDE
)

set(
    srcs

    # compile these first
    src/SerialTask.h
    src/SerialTask.cpp
    src/basespec.cpp
    src/basespec.h
    src/WordData.cpp
    src/WordData.h
    src/data_reader.cpp
    src/terms.cpp
    src/terms.h

    # the tasks that read the sources for their words, and saving, which writes the leaf headers
    src/read_crumbs_words.cpp
    src/read_crumbs_words.h
    src/read_datasets.cpp
    src/read_datasets.h
    src/save_matchables.cpp
    src/save_matchables.h

    # the tasks that work on every word and write the generated arrays
    src/discover_book_vocabulary.cpp
    src/read_links.cpp
    src/fill_reflections.cpp
    src/calculate_longest_words.cpp
    src/discover_embedded_words.cpp
    src/write_ordinal_summations.cpp
    src/read_crumbs_text.cpp
    src/create_books.cpp
    src/record_word_locations.cpp
    src/write_relations.cpp

    # the loader of the datasets the reader takes its words and links from
    importers/src/dataset.cpp
    importers/src/dataset.h
)

add_executable(${CMAKE_PROJECT_NAME} ${srcs})
target_link_libraries(${CMAKE_PROJECT_NAME} matchablemaker_static Threads::Threads)
include_directories(src importers/src)
add_dependencies(${CMAKE_PROJECT_NAME} unpack_data)
install(TARGETS ${CMAKE_PROJECT_NAME} DESTINATION bin)

# import_datasets writes each source as a dataset, and bake_datasets bakes each dataset written by hand
# beside them: both link every importer of importers/src, found again at each build, so a new importer
# needs no line here
file(GLOB importers_srcs CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/importers/src/*.cpp)
list(REMOVE_ITEM importers_srcs
    ${CMAKE_CURRENT_SOURCE_DIR}/importers/src/import_datasets.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/importers/src/bake_datasets.cpp
)
add_library(importers OBJECT ${importers_srcs})
target_include_directories(importers PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/importers/src)
target_link_libraries(importers PUBLIC matchablemaker_static)
foreach(program import_datasets bake_datasets)
    add_executable(${program} importers/src/${program}.cpp)
    target_link_libraries(${program} importers)
    install(TARGETS ${program} DESTINATION bin)
endforeach()
