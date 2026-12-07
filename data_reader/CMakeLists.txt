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
    ${CMAKE_CURRENT_SOURCE_DIR}/stage_0/include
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
    stage_0/src/Stage0Data.cpp
    stage_0/src/Stage0Data.h
    src/data_reader.cpp
    src/terms.cpp
    src/terms.h

    # the tasks that read the sources for their words, and saving, which writes the leaf headers
    stage_0/src/read_crumbs.cpp
    stage_0/src/read_crumbs.h
    stage_0/src/read_datasets.cpp
    stage_0/src/read_datasets.h
    stage_0/src/save_matchables.cpp
    stage_0/src/save_matchables.h

    # the tasks that work on every word and write the generated arrays
    stage_1/src/discover_book_vocabulary.cpp
    stage_1/src/read_links.cpp
    stage_1/src/fill_reflections.cpp
    stage_1/src/calculate_longest_words.cpp
    stage_1/src/discover_embedded_words.cpp
    stage_1/src/generate_ordinal_summation_header.cpp
    stage_1/src/read_crumbs.cpp
    stage_1/src/create_books.cpp
    stage_1/src/record_word_locations.cpp
    stage_1/src/write_relations.cpp

    # the loader of the datasets the reader takes its words and links from
    importers/src/dataset.cpp
    importers/src/dataset.h
)

add_executable(${CMAKE_PROJECT_NAME} ${srcs})
target_link_libraries(${CMAKE_PROJECT_NAME} matchablemaker_static Threads::Threads)
include_directories(src stage_0/src stage_1/src importers/src)
add_dependencies(${CMAKE_PROJECT_NAME} ex_3201)
add_dependencies(${CMAKE_PROJECT_NAME} ex_3202)
add_dependencies(${CMAKE_PROJECT_NAME} ex_3203)
add_dependencies(${CMAKE_PROJECT_NAME} ex_51155-0)
add_dependencies(${CMAKE_PROJECT_NAME} ex_Crumbs)
install(TARGETS ${CMAKE_PROJECT_NAME} DESTINATION bin)
# the dataset written by hand, beside the unpacked sources
install(FILES data/shtroizel DESTINATION share/matchmaker/${CMAKE_PROJECT_NAME}/data)

# import_datasets writes each source as a dataset: every importer of importers/src, found again at each
# build, so a new importer needs no line here
file(GLOB importers_srcs CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/importers/src/*.cpp)
add_executable(import_datasets ${importers_srcs})
target_include_directories(import_datasets PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/importers/src)
target_link_libraries(import_datasets matchablemaker_static)
install(TARGETS import_datasets DESTINATION bin)
