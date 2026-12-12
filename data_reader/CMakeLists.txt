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

##### install extracted data #####
file(MAKE_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/3201)
file(MAKE_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/3202)
file(MAKE_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/3203)
file(MAKE_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/51155)
file(MAKE_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/Crumbs)
add_custom_target(ex_3201 ALL)
add_custom_command(
    TARGET ex_3201
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E tar xvf ${PROJECT_SOURCE_DIR}/data/3201/3201.zip
    COMMAND ${CMAKE_COMMAND} -E tar xvf ${PROJECT_SOURCE_DIR}/data/3201/files.zip
    WORKING_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/3201
    COMMENT "Unpacking 3201..."
    VERBATIM
)
add_custom_target(ex_3202 ALL)
add_custom_command(
    TARGET ex_3202
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E tar xvf ${PROJECT_SOURCE_DIR}/data/3202/3202.zip
    COMMAND ${CMAKE_COMMAND} -E tar xvf ${PROJECT_SOURCE_DIR}/data/3202/files.zip
    WORKING_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/3202
    COMMENT "Unpacking 3202..."
    VERBATIM
)
add_custom_target(ex_3203 ALL)
add_custom_command(
    TARGET ex_3203
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E tar xvf ${PROJECT_SOURCE_DIR}/data/3203/3203.zip
    COMMAND ${CMAKE_COMMAND} -E tar xvf ${PROJECT_SOURCE_DIR}/data/3203/files.zip
    WORKING_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/3203
    COMMENT "Unpacking 3203..."
    VERBATIM
)
add_custom_target(ex_51155-0 ALL)
add_custom_command(
    TARGET ex_51155-0
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E tar xvf ${PROJECT_SOURCE_DIR}/data/51155/51155-0.zip
    WORKING_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/51155
    COMMENT "Unpacking 5115-0..."
    VERBATIM
)
add_custom_target(ex_Crumbs ALL)
add_custom_command(
    TARGET ex_Crumbs
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E tar xvf ${PROJECT_SOURCE_DIR}/data/Crumbs/Crumbs.tar.gz
    WORKING_DIRECTORY ${CMAKE_INSTALL_PREFIX}/share/matchmaker/${CMAKE_PROJECT_NAME}/data/Crumbs
    COMMENT "Unpacking Crumbs..."
    VERBATIM
)

set(
    srcs

    # compile these first
    src/SerialTask.h
    src/SerialTask.cpp
    src/base.cpp
    src/base.h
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
    src/generate_ordinal_summation_header.cpp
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
add_dependencies(${CMAKE_PROJECT_NAME} ex_3201)
add_dependencies(${CMAKE_PROJECT_NAME} ex_3202)
add_dependencies(${CMAKE_PROJECT_NAME} ex_3203)
add_dependencies(${CMAKE_PROJECT_NAME} ex_51155-0)
add_dependencies(${CMAKE_PROJECT_NAME} ex_Crumbs)
install(TARGETS ${CMAKE_PROJECT_NAME} DESTINATION bin)
# the datasets written by hand, each a file of data, beside the unpacked sources, found again at each
# build, so a new fork needs no line here
file(GLOB written_by_hand LIST_DIRECTORIES false CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/data/*)
install(FILES ${written_by_hand} DESTINATION share/matchmaker/${CMAKE_PROJECT_NAME}/data)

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
