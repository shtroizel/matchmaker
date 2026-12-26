cmake_minimum_required(VERSION 3.16.3)

# matchmaker checks, labeled by the point in the build they check:
#     generator  scripts/generate_code.py and src/tree.cpp (the leaf table), with no data read, and
#                src/arrays.cpp and src/relations.cpp on arrays laid out as the data reader writes
#                them, in each form
#     options    option parsing in the build scripts (-h comes last, so nothing is built)
#     array_form workspace_common's check of the form the generated arrays are compiled in (ARRAY_FORM),
#                and of the form the data reader wrote them in
#     time_compiles  scripts/time_compile.py, the launcher build_and_install.py --time-compiles runs
#                each compile through
#     link       workspace_common's linker choice, link pool estimate and library size check
#     order      order.py's sort rules on fixtures/order, and its today rule against matchable's
#     reader     the data reader, on small fixture data and the datasets written from it: the basespecs it
#                reads, the words it keeps, the leaf headers it saves, its rules for cutting the
#                generated arrays into compiled files and for splitting a term into the terms embedded
#                in it, the links it takes from datasets, and every file data_reader writes
#     importers  the importers, which write each foreign source as a dataset: their rules on small inputs,
#                the datasets they write from the reader fixture data and from sources in Mac Roman and
#                code page 437, and what loads as a dataset
#     full_data  the importers on all of data_reader/data, and the words the data reader keeps from the
#                datasets they write (about 2 minutes; -LE full_data skips it)
#     toolchain  option parsing, the source check and the toolchain's place in a root in
#                build_toolchain.py (nothing is built)
#     root       the root build_and_install.py builds into, by the tree it lies in and by --root, a
#                root that can't be written, and the program it builds there first, here with the
#                system compiler and without its terminal windows and its window
#     mini_build build_and_install.py on the fixture data, then the library it installs, again with -e,
#                then units of words loaded on top, again with the base q, again with -S (the system
#                compiler), again with one more dictionary word, and the data reader again with -r -f,
#                on the same data, on moved book text, on the data without that word, with another
#                array budget and with the text form of the arrays (with the toolchain and with -S),
#                the program each of these builds into its root, a root's program after the
#                compiler or the source tree changes, and matchable's tests in a bake, all passing
#                and one failing
#                (about 12 minutes; build_and_install.py runs every label but this one before it
#                builds matchable). The pinned toolchain builds the others, and these tests build
#                with this compiler. The toolchain is the one in -DMM_TOOLCHAIN=<LLVM install> (or
#                MM_TOOLCHAIN in the environment), else the one of this tree's default root, which
#                the first run builds there (about 7 CPU hours, once per root). Each mini build's
#                root gets a link to it
#
# The reader_ tests compare what the reader keeps and writes with test/fixtures/reader/expected; after a
# deliberate change, UPDATE_EXPECTED=1 ctest -R reader_ rewrites those files (review the diff)
#
# cmake -S test -B <build dir> && cmake --build <build dir> && ctest --test-dir <build dir> -L <label>

project(matchmaker_tests)

# optimized like build_and_install.py builds the reader; unoptimized, reader_full takes minutes
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(MATCHMAKER_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(GENERATE_CODE ${MATCHMAKER_ROOT}/scripts/generate_code.py)
set(FIXTURES ${CMAKE_CURRENT_SOURCE_DIR}/fixtures)

include_directories(
    ${MATCHMAKER_ROOT}/../matchable/include
    ${MATCHMAKER_ROOT}/include
    ${MATCHMAKER_ROOT}/data_reader/src
    ${MATCHMAKER_ROOT}/src
)

enable_testing()

# routing_<name>: the leaf table generate_code.py makes from a leaf list must send every term to the last
# leaf whose first word is not after it
function(add_routing_test name leaf_list)
    set(workspace ${CMAKE_CURRENT_BINARY_DIR}/tree_${name})
    add_custom_command(
        OUTPUT ${workspace}/generated_src/tree_data.cpp ${workspace}/tree.cmake
        COMMAND ${CMAKE_COMMAND} -E make_directory ${workspace}/generated_src
        COMMAND ${Python3_EXECUTABLE} ${GENERATE_CODE} -p -w ${workspace} -l ${leaf_list}
        DEPENDS ${leaf_list} ${GENERATE_CODE}
        VERBATIM
    )

    add_executable(routing_${name}
        routing_check.cpp
        ${MATCHMAKER_ROOT}/src/tree.cpp
        ${workspace}/generated_src/tree_data.cpp
    )
    target_compile_options(routing_${name} PRIVATE -Wall -Werror -Wextra)
    set_source_files_properties(${workspace}/generated_src/tree_data.cpp PROPERTIES
        COMPILE_OPTIONS "-include;${CMAKE_CURRENT_SOURCE_DIR}/stub_leaves.h"
    )

    add_test(NAME routing_${name} COMMAND routing_${name} ${leaf_list} ${workspace}/tree.cmake)
    set_tests_properties(routing_${name} PROPERTIES LABELS "generator;reader")
endfunction()

add_routing_test(small ${FIXTURES}/leaf_list_small)


# arrays, arrays_binary: the library gives each array the data reader writes the ints of its own file,
# in the text form and in the binary form. arrays_fixture writes the files with the reader's writer, each
# holding one int that no other file has: the arrays written whole, the ones written in units (one unit
# each) and the single ints, the shifts and the count of ordinal summations
add_executable(arrays_fixture arrays_fixture.cpp)
target_compile_options(arrays_fixture PRIVATE -Wall -Werror -Wextra)
set(ARRAYS_WHOLE leaf_firsts lengths length_firsts length_counts book_chapter_starts book_groups headings
    book_title_starts book_author_starts)
set(ARRAYS_IN_UNITS from_longest as_longest used_in_book locations chapters synonyms antonyms embedded
    ordinal_summations)
set(ARRAYS_SHIFTS unit_shift location_shift synonyms_shift antonyms_shift embedded_shift
    ordinal_summations_shift ordinal_summations_count)
function(add_arrays_test name form)
    set(fixture ${CMAKE_CURRENT_BINARY_DIR}/${name}_files)
    set(written ${fixture}/arrays_expected.inc)
    set(sources "")
    foreach(array ${ARRAYS_WHOLE} ${ARRAYS_SHIFTS})
        list(APPEND written ${fixture}/arrays/${array}.inc)
    endforeach()
    foreach(array ${ARRAYS_IN_UNITS})
        list(APPEND written ${fixture}/arrays/${array}.inc)
        list(APPEND sources ${fixture}/arrays/${array}_0.cpp)
    endforeach()
    if(form STREQUAL "binary")
        foreach(array ${ARRAYS_WHOLE})
            list(APPEND sources ${fixture}/arrays/${array}.cpp)
        endforeach()
        foreach(source ${sources})
            string(REGEX REPLACE "cpp$" "bin" binary ${source})
            list(APPEND written ${binary})
        endforeach()
    endif()
    add_custom_command(
        OUTPUT ${written} ${sources}
        COMMAND arrays_fixture ${fixture} ${form} ${ARRAYS_WHOLE} -- ${ARRAYS_IN_UNITS} -- ${ARRAYS_SHIFTS}
        DEPENDS arrays_fixture
        VERBATIM
    )
    add_executable(${name}_check arrays_check.cpp ${MATCHMAKER_ROOT}/src/arrays.cpp ${sources} ${written})
    target_include_directories(${name}_check PRIVATE ${fixture})
    target_compile_options(${name}_check PRIVATE -Wall -Werror -Wextra)
    if(form STREQUAL "binary")
        target_compile_definitions(${name}_check PRIVATE MM_ARRAYS_BINARY)
    endif()
    add_test(NAME ${name} COMMAND ${name}_check)
    set_tests_properties(${name} PROPERTIES LABELS generator)
endfunction()
add_arrays_test(arrays text)
add_arrays_test(arrays_binary binary)


# relations: the library reads each term's synonyms, antonyms and embedded terms from arrays of alphabetic
# indexes cut into blocks of terms
add_executable(relations_check relations_check.cpp ${MATCHMAKER_ROOT}/src/relations.cpp)
target_compile_options(relations_check PRIVATE -Wall -Werror -Wextra)
add_test(NAME relations COMMAND relations_check)
set_tests_properties(relations PROPERTIES LABELS generator)


# generate_code.py refuses bad leaf lists with a message naming the problem
function(add_generator_refusal_test name expected)
    add_test(
        NAME generator_refuses_${name}
        COMMAND ${Python3_EXECUTABLE} ${GENERATE_CODE}
                -p -w ${CMAKE_CURRENT_BINARY_DIR}/refused_${name} ${ARGN}
    )
    set_tests_properties(generator_refuses_${name} PROPERTIES
        LABELS generator
        PASS_REGULAR_EXPRESSION "${expected}"
    )
endfunction()

add_generator_refusal_test(no_list "a leaf list is required")
add_generator_refusal_test(empty "no leaves" -l ${FIXTURES}/leaf_list_empty)
add_generator_refusal_test(no_word "line 2: expected a leaf name and its first word"
    -l ${FIXTURES}/leaf_list_no_word
)
add_generator_refusal_test(bad_name "line 2: leaf name \"bad-name\" is not letters, digits and underscores"
    -l ${FIXTURES}/leaf_list_bad_name
)
add_generator_refusal_test(twice "line 2: leaf name \"l00\" appears twice"
    -l ${FIXTURES}/leaf_list_twice
)

# generator_keeps_arrays: in a workspace an earlier run filled, generate_code.py removes the source and the
# symbols header of a leaf that is no longer listed and keeps what the data reader wrote beside them
add_test(
    NAME generator_keeps_arrays
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/generate_code_check.py ${GENERATE_CODE}
            ${CMAKE_CURRENT_BINARY_DIR}/generator_keeps_arrays
)
set_tests_properties(generator_keeps_arrays PROPERTIES LABELS generator)


# leaf_cuts: the data reader's leaf cut rule and leaf names
add_executable(leaf_cuts_check leaf_cuts_check.cpp)
target_compile_options(leaf_cuts_check PRIVATE -Wall -Werror -Wextra)
add_test(NAME leaf_cuts COMMAND leaf_cuts_check)
set_tests_properties(leaf_cuts PROPERTIES LABELS reader)


# array_cuts: the data reader's rule for cutting the generated arrays into units and groups
add_executable(array_cuts_check array_cuts_check.cpp)
target_compile_options(array_cuts_check PRIVATE -Wall -Werror -Wextra)
add_test(NAME array_cuts COMMAND array_cuts_check)
set_tests_properties(array_cuts PROPERTIES LABELS reader)


# embedded_split: the data reader's split of a term into the terms embedded in it
add_executable(embedded_split_check embedded_split_check.cpp)
target_compile_options(embedded_split_check PRIVATE -Wall -Werror -Wextra)
add_test(NAME embedded_split COMMAND embedded_split_check)
set_tests_properties(embedded_split PROPERTIES LABELS reader)


# the data reader without its main, with the loader of the datasets it reads, and MatchableMaker, which
# it saves leaves with; an object library, so every task's object is linked and sets its own run function,
# as in data_reader, which the suite builds too
set(READER_SRC ${MATCHMAKER_ROOT}/data_reader/src)
set(IMPORTERS_SRC ${MATCHMAKER_ROOT}/data_reader/importers/src)
file(GLOB reader_srcs ${READER_SRC}/*.cpp)
list(REMOVE_ITEM reader_srcs ${READER_SRC}/data_reader.cpp)
find_package(Threads REQUIRED)
add_library(matchablemaker_for_tests STATIC ${MATCHMAKER_ROOT}/../matchable/src/MatchableMaker.cpp)
add_library(reader OBJECT ${reader_srcs} ${IMPORTERS_SRC}/dataset.cpp)
target_include_directories(reader PUBLIC
    ${READER_SRC}
    ${IMPORTERS_SRC}
    ${MATCHMAKER_ROOT}/data_reader/include
    ${MATCHMAKER_ROOT}/data_reader/common
)
target_compile_options(reader PUBLIC -Wall -Werror -Wextra)
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(reader PUBLIC -Wno-dangling-reference)
endif()
target_link_libraries(reader PUBLIC matchablemaker_for_tests Threads::Threads)

add_executable(data_reader ${READER_SRC}/data_reader.cpp)
target_link_libraries(data_reader reader)

add_executable(reader_fixture reader_fixture.cpp)
target_link_libraries(reader_fixture reader)

# crumbs_hour: the post hour conversion both book tasks share (data_reader/common)
add_executable(crumbs_hour_check crumbs_hour_check.cpp)
target_link_libraries(crumbs_hour_check reader)
add_test(NAME crumbs_hour COMMAND crumbs_hour_check)
set_tests_properties(crumbs_hour PROPERTIES LABELS reader)

set(READER_DATA ${FIXTURES}/reader/data)
set(READER_EXPECTED ${FIXTURES}/reader/expected)
# the datasets the importers write and the bake bakes from the fixture data, which the import_ and bake_
# tests compare with these files
set(READER_DATASETS ${FIXTURES}/importers/expected)


# basespec_<name>: the basespecs of data_reader/data/basespecs, read against the fixture's datasets: each
# one's name, and its entries in listed order with what each names and its marks
# (test/fixtures/basespecs/expected/<name>). basespec_reduced is all with two of its word lists marked
# annotate_only, basespec_small declares the one mark it uses and names no book, and basespec_unmarked
# declares none
set(BASESPECS ${MATCHMAKER_ROOT}/data_reader/data/basespecs)
set(BASESPEC_FIXTURES ${FIXTURES}/basespecs)
set(READER_BASESPECS ${FIXTURES}/reader/basespecs)
add_executable(basespec_check basespec_check.cpp)
target_link_libraries(basespec_check reader)
function(add_basespec_test name file)
    add_test(
        NAME basespec_${name}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
                ${BASESPEC_FIXTURES}/expected/${name}
                $<TARGET_FILE:basespec_check> ${file} ${READER_DATASETS}
    )
    set_tests_properties(basespec_${name} PROPERTIES LABELS reader)
endfunction()
foreach(name all q)
    add_basespec_test(${name} ${BASESPECS}/${name})
endforeach()
add_basespec_test(reduced ${READER_BASESPECS}/reduced)
foreach(name small unmarked)
    add_basespec_test(${name} ${BASESPEC_FIXTURES}/accepted/${name})
endforeach()

# basespec_refuses_<name>: a file that is no basespec is refused with the reason: one that is no matchable
# text of a basespec, a name that is neither a dataset's nor a book's, or both's, and a mark a book can't
# take. folder_entry lists Crumbs, the book's folder in the data directory, which is no dataset, and not the
# name a basespec names the book by
function(add_basespec_refusal_test name expected file datasets)
    add_test(NAME basespec_refuses_${name} COMMAND basespec_check ${file} ${datasets})
    set_tests_properties(basespec_refuses_${name} PROPERTIES
        LABELS reader PASS_REGULAR_EXPRESSION ": ${expected}"
    )
endfunction()
foreach(refusal
    "version|is matchable text of a version this reader doesn't know"
    "undeclared_mark|has a syntax error: line 7: a value of a property the matchable doesn't declare"
    "two_matchables|holds other than one matchable named basespec"
    "other_matchable|holds other than one matchable named basespec"
    "plain_names|the names of its entries are not strings"
    "other_property|its properties are not marks of a basespec: int8_t annotate_only and int8_t wall"
    "other_type|its properties are not marks of a basespec: int8_t annotate_only and int8_t wall"
    "no_attribute|has no base attribute"
    "empty_attribute|has no base attribute"
    "no_entries|lists no dataset and no book"
    "unknown_entry|'moby-word-plurals' names no dataset and no book"
    "path_entry|'\\.\\./expected/fallows' names no dataset and no book"
    "folder_entry|'Crumbs' names no dataset and no book"
    "book_annotates|'crumbs' is a book, and annotate_only marks a dataset"
    "book_walled|'crumbs' is a book, and wall marks a dataset"
    "mark_two|'fallows': annotate_only is not a 0 or a 1"
    "mark_list|'crumbs-hints': wall is not a 0 or a 1"
)
    string(REPLACE "|" ";" refusal "${refusal}")
    list(GET refusal 0 name)
    list(GET refusal 1 expected)
    add_basespec_refusal_test(${name} "${expected}" ${BASESPEC_FIXTURES}/refused/${name} ${READER_DATASETS})
endforeach()
add_basespec_refusal_test(no_file "cannot be read" ${BASESPEC_FIXTURES}/refused/no_file ${READER_DATASETS})
add_basespec_refusal_test(dataset_and_book "'crumbs' names a dataset and a book"
    ${BASESPEC_FIXTURES}/refused/dataset_and_book ${BASESPEC_FIXTURES}/named_as_a_book
)
# basespec_refuses_entry_twice: a basespec names each entry once, and a line that names one again is refused
# by its number
add_test(
    NAME basespec_refuses_entry_twice
    COMMAND basespec_check ${BASESPEC_FIXTURES}/refused/entry_twice ${READER_DATASETS}
)
set_tests_properties(basespec_refuses_entry_twice PROPERTIES
    LABELS reader
    PASS_REGULAR_EXPRESSION
        "entry_twice: has a syntax error: line 10: the variant fallows, which the matchable already has"
)
# basespec_refuses_stops: and basespec_check, like the reader, ends there with another exit status than 0
add_test(
    NAME basespec_refuses_stops
    COMMAND basespec_check ${BASESPEC_FIXTURES}/refused/unknown_entry ${READER_DATASETS}
)
set_tests_properties(basespec_refuses_stops PROPERTIES LABELS reader WILL_FAIL TRUE)


# reader_words_<name>: the words the data reader keeps from the fixture data and its datasets for the
# entries of a basespec, with their properties (test/fixtures/reader/expected/<name>): for the basespecs of
# data_reader/data/basespecs, and for basespecs of test/fixtures/reader/basespecs, which name one source
# each or, reduced, what all names with two word lists that annotate
function(add_reader_words_test name basespec_file)
    add_test(
        NAME reader_words_${name}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
                ${READER_EXPECTED}/${name}
                $<TARGET_FILE:reader_fixture> ${READER_DATA} ${READER_DATASETS} ${basespec_file}
                ${CMAKE_CURRENT_BINARY_DIR}/reader_words_${name} ${ARGN}
    )
    set_tests_properties(reader_words_${name} PROPERTIES LABELS reader)
endfunction()

foreach(name 3201 3202 3203 hints crumbs reduced)
    add_reader_words_test(${name} ${READER_BASESPECS}/${name})
endforeach()
foreach(name all q)
    add_reader_words_test(${name} ${BASESPECS}/${name})
endforeach()
# reader_words_shtroizel: the words of the dataset written by hand, which is kept with the data, saved too
add_reader_words_test(shtroizel ${READER_BASESPECS}/shtroizel save)

# reader_refuses_dataset: the reader says which dataset doesn't load and why, here a file that holds a
# dataset of another name; reader_refuses_dataset_stops: and it stops there
foreach(name reader_refuses_dataset reader_refuses_dataset_stops)
    add_test(
        NAME ${name}
        COMMAND reader_fixture ${READER_DATA} ${FIXTURES}/reader/refused ${READER_BASESPECS}/3202
                ${CMAKE_CURRENT_BINARY_DIR}/${name}
    )
endforeach()
set_tests_properties(reader_refuses_dataset PROPERTIES
    LABELS reader
    PASS_REGULAR_EXPRESSION
        "refused/moby-thesaurus: is the dataset 'moby-word-single', which is not its file's name"
)
set_tests_properties(reader_refuses_dataset_stops PROPERTIES LABELS reader WILL_FAIL TRUE)

# reader_header: the leaf list and the leaf header saving writes for words added as the reader's sources
# add them, byte for byte
add_executable(reader_header_check reader_header_check.cpp)
target_link_libraries(reader_header_check reader)
add_test(
    NAME reader_header
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py ${READER_EXPECTED}/header
            $<TARGET_FILE:reader_header_check> ${READER_DATA} ${CMAKE_CURRENT_BINARY_DIR}/reader_header
)
set_tests_properties(reader_header PROPERTIES LABELS reader)

# reader_lookups: the data reader's word table passes the lookup checks mini_library_check runs on a
# library, itself and through the functions of terms.h, and it holds the terms of the mini library's dump
# at the dump's indexes
add_executable(reader_lookups_check reader_lookups_check.cpp)
target_link_libraries(reader_lookups_check reader)
add_test(
    NAME reader_lookups
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_terms.py
            ${READER_EXPECTED}/mini_library
            $<TARGET_FILE:reader_lookups_check> ${READER_DATA} ${READER_DATASETS}
            ${CMAKE_CURRENT_BINARY_DIR}/reader_lookups
            ${READER_BASESPECS}/all_but_shtroizel ${READER_BASESPECS}/shtroizel
)
set_tests_properties(reader_lookups PROPERTIES LABELS reader)

# reader_links: the data reader's linking and its reflections on the datasets of
# test/fixtures/reader_links/datasets, by the basespec beside them: the hint words, which it walls, and the
# words of the dataset `dictionary` are the terms, and two datasets that only annotate link them. It holds
# which word each word of a dataset means, the wall around the hint words, the order of a term's links
# and the reflections. The expected lists are the ones the reader's tasks gave when they read the sources
# those datasets were imported from. reader_links_wall_last: the same lists from a basespec that names the
# walled dataset last
add_executable(reader_links_check reader_links_check.cpp)
target_link_libraries(reader_links_check reader)
foreach(name basespec basespec_wall_last)
    string(REPLACE basespec links test ${name})
    add_test(
        NAME reader_${test}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
                ${FIXTURES}/reader_links/expected/links
                $<TARGET_FILE:reader_links_check> ${FIXTURES}/reader_links/${name}
                ${FIXTURES}/reader_links/datasets
    )
    set_tests_properties(reader_${test} PROPERTIES LABELS reader)
endforeach()

# reader_links_antonyms: a dataset whose links are antonyms alone gives them, each with its reflection
add_test(
    NAME reader_links_antonyms
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${FIXTURES}/reader_links/antonyms/expected
            $<TARGET_FILE:reader_links_check> ${FIXTURES}/reader_links/antonyms/basespec
            ${FIXTURES}/reader_links/antonyms/datasets
)
set_tests_properties(reader_links_antonyms PROPERTIES LABELS reader)

# reader_writes: every file data_reader writes from the fixture data and its datasets by the basespec all, run
# as build_and_install.py runs it, by the SHA-256 of its content: the leaf headers, the leaf list, the
# book vocabulary and the generated arrays, here in the text form, which is the same on every machine. A
# leaf budget of 10 gives several leaves, and an array budget of 350 a file or a few for each array.
# reader_writes_q: the same by the basespec q. The expected files list what the two readers wrote that this
# one was made of. reader_writes_no_book: by a basespec that names the datasets of all and no book, the reader
# runs no task of a book and writes arrays that hold no book
function(add_reader_writes_test name basespec_file)
    add_test(
        NAME ${name}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
                ${READER_EXPECTED}/${name}
                ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/reader_writes.py
                $<TARGET_FILE:data_reader> ${READER_DATA} ${READER_DATASETS} ${basespec_file}
                ${CMAKE_CURRENT_BINARY_DIR}/${name} 3 10 350 text
    )
    set_tests_properties(${name} PROPERTIES LABELS reader)
endfunction()
add_reader_writes_test(reader_writes ${BASESPECS}/all)
add_reader_writes_test(reader_writes_q ${BASESPECS}/q)
add_reader_writes_test(reader_writes_no_book ${READER_BASESPECS}/no_book)

# reader_defaults: given its two directories, its basespec and its workspace alone, data_reader writes what
# the arguments that state its defaults give
add_test(
    NAME reader_defaults
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/reader_defaults_check.py
            $<TARGET_FILE:data_reader> ${READER_DATA} ${READER_DATASETS} ${BASESPECS}/all
            ${CMAKE_CURRENT_BINARY_DIR}/reader_defaults
)
set_tests_properties(reader_defaults PROPERTIES LABELS reader)

# reader_stops: data_reader stops at a task that fails, here the first that writes a binary array, into a
# workspace whose path holds a quote, and runs no task after it
add_test(
    NAME reader_stops
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/reader_stops_check.py
            $<TARGET_FILE:data_reader> ${READER_DATA} ${READER_DATASETS} ${BASESPECS}/all
            ${CMAKE_CURRENT_BINARY_DIR}/reader_stops
)
set_tests_properties(reader_stops PROPERTIES LABELS reader)

# reader_refuses_<argument>: data_reader prints its usage for an argument it can't take, and for too few
# and too many
function(add_reader_refuses_test name)
    add_test(
        NAME reader_refuses_${name}
        COMMAND data_reader ${READER_DATA} ${READER_DATASETS} ${BASESPECS}/all
                ${CMAKE_CURRENT_BINARY_DIR}/reader_refuses ${ARGN}
    )
    set_tests_properties(reader_refuses_${name} PROPERTIES
        LABELS reader PASS_REGULAR_EXPRESSION "program expects 4 to 8 arguments"
    )
endfunction()
add_reader_refuses_test(leaf_budget 3 0 350 text)
add_reader_refuses_test(array_budget 3 10 0 text)
add_reader_refuses_test(array_form 3 10 350 octal)
add_reader_refuses_test(a_ninth_argument 3 10 350 text more)
add_test(
    NAME reader_refuses_three_arguments
    COMMAND data_reader ${READER_DATA} ${READER_DATASETS} ${BASESPECS}/all
)
set_tests_properties(reader_refuses_three_arguments PROPERTIES
    LABELS reader PASS_REGULAR_EXPRESSION "program expects 4 to 8 arguments"
)

# reader_refuses_basespec: data_reader says why a file is no basespec it can read, here one that names a
# dataset the datasets directory lacks, before it writes anything; reader_refuses_basespec_stops: and it
# stops there
foreach(name reader_refuses_basespec reader_refuses_basespec_stops)
    add_test(
        NAME ${name}
        COMMAND data_reader ${READER_DATA} ${READER_DATASETS} ${BASESPEC_FIXTURES}/refused/unknown_entry
                ${CMAKE_CURRENT_BINARY_DIR}/reader_refuses_basespec
    )
endforeach()
set_tests_properties(reader_refuses_basespec PROPERTIES
    LABELS reader
    PASS_REGULAR_EXPRESSION "unknown_entry: 'moby-word-plurals' names no dataset and no book"
    FAIL_REGULAR_EXPRESSION "------>"
)
set_tests_properties(reader_refuses_basespec_stops PROPERTIES LABELS reader WILL_FAIL TRUE)

# reader_saved: saving writes one header per leaf with words, declaring exactly its words and their
# property values, and the leaf list; the word table has the words in strict term order, each looking
# itself up
add_test(
    NAME reader_saved
    COMMAND reader_fixture ${READER_DATA} ${READER_DATASETS} ${BASESPECS}/all
            ${CMAKE_CURRENT_BINARY_DIR}/reader_saved save
)
set_tests_properties(reader_saved PROPERTIES
    LABELS reader
    FIXTURES_SETUP reader_saved
    PASS_REGULAR_EXPRESSION "saved [0-9]+ leaves, [0-9]+ words, [0-9]+ values: ok"
)

# reader_saved_grown: the same with the default leaf budget, which puts every fixture word in one leaf, so
# its header declares more words than one line holds and grows the type with the rest, as the headers of
# a full build do
add_test(
    NAME reader_saved_grown
    COMMAND reader_fixture ${READER_DATA} ${READER_DATASETS} ${BASESPECS}/all
            ${CMAKE_CURRENT_BINARY_DIR}/reader_saved_grown save
)
set_tests_properties(reader_saved_grown PROPERTIES
    LABELS reader
    ENVIRONMENT LEAF_BUDGET=170
    FIXTURES_SETUP reader_saved_grown
    PASS_REGULAR_EXPRESSION "saved 1 leaves, [0-9]+ words, [0-9]+ values: ok"
)

# reader_round_trip, reader_round_trip_grown: each leaf header those two wrote, loaded with
# MatchableMaker and saved again, is the same file byte for byte
add_executable(leaf_round_trip_check leaf_round_trip_check.cpp)
target_compile_options(leaf_round_trip_check PRIVATE -Wall -Werror -Wextra)
target_link_libraries(leaf_round_trip_check matchablemaker_for_tests)
add_test(
    NAME reader_round_trip
    COMMAND leaf_round_trip_check ${CMAKE_CURRENT_BINARY_DIR}/reader_saved/out
            ${CMAKE_CURRENT_BINARY_DIR}/reader_round_trip
)
add_test(
    NAME reader_round_trip_grown
    COMMAND leaf_round_trip_check ${CMAKE_CURRENT_BINARY_DIR}/reader_saved_grown/out
            ${CMAKE_CURRENT_BINARY_DIR}/reader_round_trip_grown
)
set_tests_properties(reader_round_trip PROPERTIES LABELS reader FIXTURES_REQUIRED reader_saved)
set_tests_properties(reader_round_trip_grown PROPERTIES
    LABELS reader FIXTURES_REQUIRED reader_saved_grown
)



# full_data: the words the data reader keeps from all of data_reader/data and the datasets import_full and
# bake_full write from it, by each basespec of data_reader/data/basespecs and by the tests' basespec
# reduced; reader_full.py checks how the three relate and prints counts compared with expected/full
set(FULL_DATA ${CMAKE_CURRENT_BINARY_DIR}/full_data)
set(IMPORT_FULL ${CMAKE_CURRENT_BINARY_DIR}/import_full)
add_test(
    NAME full_data_unpack
    COMMAND ${CMAKE_COMMAND} -DDATA=${MATCHMAKER_ROOT}/data_reader/data -DOUT=${FULL_DATA}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/extract_data.cmake
)
set_tests_properties(full_data_unpack PROPERTIES LABELS full_data FIXTURES_SETUP full_data)

# full_data_unpack_rules: extract_data.cmake on made-up archives
add_test(
    NAME full_data_unpack_rules
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/extract_data_check.py ${CMAKE_COMMAND}
            ${CMAKE_CURRENT_SOURCE_DIR}/extract_data.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/full_data_unpack_rules
)
set_tests_properties(full_data_unpack_rules PROPERTIES LABELS full_data)

add_test(
    NAME reader_full
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py ${READER_EXPECTED}/full
            ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/reader_full.py $<TARGET_FILE:reader_fixture>
            ${FULL_DATA} ${IMPORT_FULL} ${BASESPECS} ${READER_BASESPECS}/reduced
            ${CMAKE_CURRENT_BINARY_DIR}/reader_full
)
set_tests_properties(reader_full PROPERTIES LABELS full_data FIXTURES_REQUIRED "full_data;bake_full")



# the importers without the mains of import_datasets and bake_datasets; an object library, so each
# importer's object is linked and adds its datasets to Import. The sources are found again at each build,
# so a new importer needs no line here
file(GLOB importers_srcs CONFIGURE_DEPENDS ${IMPORTERS_SRC}/*.cpp)
list(REMOVE_ITEM importers_srcs ${IMPORTERS_SRC}/import_datasets.cpp ${IMPORTERS_SRC}/bake_datasets.cpp)
add_library(importers OBJECT ${importers_srcs})
target_include_directories(importers PUBLIC
    ${IMPORTERS_SRC}
    ${MATCHMAKER_ROOT}/data_reader/include
)
target_compile_options(importers PUBLIC -Wall -Werror -Wextra)
target_link_libraries(importers PUBLIC matchablemaker_for_tests)

add_executable(import_datasets ${IMPORTERS_SRC}/import_datasets.cpp)
target_link_libraries(import_datasets importers)
add_executable(bake_datasets ${IMPORTERS_SRC}/bake_datasets.cpp)
target_link_libraries(bake_datasets importers)

# importers_rules: each importer's rules on small inputs, each encoding's characters, and the text a
# dataset is saved as
set(IMPORT_ENCODINGS ${FIXTURES}/importers/encodings)
add_executable(importers_check importers_check.cpp)
target_link_libraries(importers_check importers)
add_test(
    NAME importers_rules
    COMMAND importers_check ${CMAKE_CURRENT_BINARY_DIR}/importers_rules ${IMPORT_ENCODINGS}
)
set_tests_properties(importers_rules PROPERTIES LABELS importers)

# bake_rules: what a fork bakes into from its parent and its collection, what the bake refuses, and the
# SHA-256 that names a baked file
add_executable(bake_check bake_check.cpp)
target_link_libraries(bake_check importers)
add_test(NAME bake_rules COMMAND bake_check ${CMAKE_CURRENT_BINARY_DIR}/bake_rules)
set_tests_properties(bake_rules PROPERTIES LABELS importers)

# <name>_clear: removes the folder import_datasets is to write into, so the tests that follow find in it
# what this run wrote and nothing an earlier run left
function(add_import_clear_test name folder label)
    add_test(NAME ${name}_clear COMMAND ${CMAKE_COMMAND} -E rm -rf ${folder})
    set_tests_properties(${name}_clear PROPERTIES LABELS ${label} FIXTURES_SETUP ${name}_clear)
endfunction()

# import_fixture: import_datasets on the reader fixture data; bake_fixture: bake_datasets on it next, into
# the same folder, for the basespec all, as a build does; import_<dataset> and bake_<dataset>: each dataset
# they write, a test for each file of test/fixtures/importers/expected, named bake_ for a dataset of the
# fixture data (UPDATE_EXPECTED=1 ctest -R "^(import|bake)_" rewrites those files)
set(IMPORT_FIXTURE ${CMAKE_CURRENT_BINARY_DIR}/import_fixture)
add_import_clear_test(import_fixture ${IMPORT_FIXTURE} importers)
add_test(NAME import_fixture COMMAND import_datasets ${READER_DATA} ${IMPORT_FIXTURE})
set_tests_properties(import_fixture PROPERTIES
    LABELS importers FIXTURES_REQUIRED import_fixture_clear FIXTURES_SETUP import_fixture
)
add_test(NAME bake_fixture COMMAND bake_datasets ${READER_DATA} ${IMPORT_FIXTURE} ${BASESPECS}/all)
set_tests_properties(bake_fixture PROPERTIES
    LABELS importers FIXTURES_REQUIRED import_fixture FIXTURES_SETUP bake_fixture
)
file(GLOB expected_datasets CONFIGURE_DEPENDS ${FIXTURES}/importers/expected/*)
foreach(expected ${expected_datasets})
    get_filename_component(dataset ${expected} NAME)
    set(step import)
    if (EXISTS ${READER_DATA}/${dataset} AND NOT IS_DIRECTORY ${READER_DATA}/${dataset})
        set(step bake)
    endif()
    add_test(
        NAME ${step}_${dataset}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
                ${expected} --file ${IMPORT_FIXTURE}/${dataset}
    )
    set_tests_properties(${step}_${dataset} PROPERTIES LABELS importers FIXTURES_REQUIRED bake_fixture)
endforeach()

# bake_parent: the folder the bake_refuses_ tests bake into, which holds the parent of their forks, the
# fixture's moby-word-acronyms, with the SHA-256 of test/fixtures/importers/expected/moby-word-acronyms
set(BAKE_FIXTURES ${FIXTURES}/bake)
set(BAKE_PARENT ${CMAKE_CURRENT_BINARY_DIR}/bake_parent)
add_import_clear_test(bake_parent ${BAKE_PARENT} importers)
add_test(NAME bake_parent COMMAND import_datasets ${READER_DATA} ${BAKE_PARENT} moby-word-acronyms)
set_tests_properties(bake_parent PROPERTIES
    LABELS importers FIXTURES_REQUIRED bake_parent_clear FIXTURES_SETUP bake_parent
)

# bake_refuses_<name>: bake_datasets stops at a dataset of the data folder it can't bake, and says why;
# bake_refuses_<name>_stops: it ends there with another exit status than 0
function(add_bake_refusal_test name expected)
    foreach(test bake_refuses_${name} bake_refuses_${name}_stops)
        add_test(NAME ${test} COMMAND bake_datasets ${BAKE_FIXTURES}/refused/${name} ${BAKE_PARENT})
        set_tests_properties(${test} PROPERTIES LABELS importers FIXTURES_REQUIRED bake_parent)
    endforeach()
    set_tests_properties(bake_refuses_${name} PROPERTIES PASS_REGULAR_EXPRESSION "${expected}")
    set_tests_properties(bake_refuses_${name}_stops PROPERTIES WILL_FAIL TRUE)
endfunction()
add_bake_refusal_test(imported_name
    "imported_name/moby-word-names: an importer writes the dataset 'moby-word-names' too"
)
add_bake_refusal_test(not_a_collection
    "not_a_collection/t: is the dataset 'u', which is not its file's name"
)
add_bake_refusal_test(no_parent "no_parent/t: its parent 'nope' is no dataset")
set(acronyms_sha256 ed635f5f4778ae4e138a3aa2be6318a146c1cc430c12f5eeed99db1c7d40782f)
string(REPEAT a 64 all_a)
add_bake_refusal_test(parent_changed
    "parent_changed/t: its parent 'moby-word-acronyms' has the SHA-256 ${acronyms_sha256}, not ${all_a}\n"
)
add_bake_refusal_test(loop "loop/a: its parent 'b' descends from it")
add_bake_refusal_test(correction
    "correction/t: corrections, 'nope': removes nothing, since the parent has no 'nope'"
)

# bake_refuses_basespec_<name>: bake_datasets stops before it bakes at a basespec that names a dataset
# beside a fork of it, the fork's parent or one further up its line, and at a file that is no basespec it
# can read; bake_refuses_basespec_<name>_stops: it ends there with another exit status than 0
function(add_bake_basespec_refusal_test name expected basespec_file)
    foreach(test bake_refuses_basespec_${name} bake_refuses_basespec_${name}_stops)
        add_test(NAME ${test} COMMAND bake_datasets ${BAKE_FIXTURES}/order ${BAKE_PARENT} ${basespec_file})
        set_tests_properties(${test} PROPERTIES LABELS importers FIXTURES_REQUIRED bake_parent)
    endforeach()
    set_tests_properties(bake_refuses_basespec_${name} PROPERTIES PASS_REGULAR_EXPRESSION "${expected}")
    set_tests_properties(bake_refuses_basespec_${name}_stops PROPERTIES WILL_FAIL TRUE)
endfunction()
add_bake_basespec_refusal_test(parent
    "basespecs/parent: 'moby-word-acronyms' is listed beside 'b-fork', which descends from it"
    ${BAKE_FIXTURES}/basespecs/parent
)
add_bake_basespec_refusal_test(grandparent
    "basespecs/grandparent: 'moby-word-acronyms' is listed beside 'a-fork', which descends from it"
    ${BAKE_FIXTURES}/basespecs/grandparent
)
add_bake_basespec_refusal_test(no_file "basespecs/no_file: cannot be read" ${BAKE_FIXTURES}/basespecs/no_file)
add_bake_basespec_refusal_test(version "refused/version: is matchable text of a version this bake doesn't know"
    ${BASESPEC_FIXTURES}/refused/version
)
add_bake_basespec_refusal_test(syntax
    "refused/entry_twice: has a syntax error: line 10: the variant fallows, which the matchable already has"
    ${BASESPEC_FIXTURES}/refused/entry_twice
)
add_bake_basespec_refusal_test(no_basespec "moby-word-acronyms: holds no matchable named basespec"
    ${READER_DATASETS}/moby-word-acronyms
)

add_test(NAME bake_usage COMMAND bake_datasets)
set_tests_properties(bake_usage PROPERTIES
    LABELS importers PASS_REGULAR_EXPRESSION "expects 2 or 3 arguments"
)

# bake_order: bake_datasets bakes a fork after its parent, here a-fork after b-fork, which names the
# SHA-256 of test/fixtures/bake/expected/b-fork, for a basespec that names a-fork without its line of parents;
# bake_order_<name>: each as that folder holds it
set(BAKE_ORDER ${CMAKE_CURRENT_BINARY_DIR}/bake_order)
add_import_clear_test(bake_order ${BAKE_ORDER} importers)
add_test(NAME bake_order_parent COMMAND import_datasets ${READER_DATA} ${BAKE_ORDER} moby-word-acronyms)
set_tests_properties(bake_order_parent PROPERTIES
    LABELS importers FIXTURES_REQUIRED bake_order_clear FIXTURES_SETUP bake_order_parent
)
add_test(
    NAME bake_order
    COMMAND bake_datasets ${BAKE_FIXTURES}/order ${BAKE_ORDER} ${BAKE_FIXTURES}/basespecs/order
)
string(CONCAT baked_in_order
    "^b-fork: 3 words, 0 synonyms, 0 antonyms\n"
    "a-fork: 2 words, 2 synonyms, 0 antonyms\n$"
)
set_tests_properties(bake_order PROPERTIES
    LABELS importers
    FIXTURES_REQUIRED bake_order_parent
    FIXTURES_SETUP bake_order
    PASS_REGULAR_EXPRESSION "${baked_in_order}"
)
foreach(name a-fork b-fork)
    add_test(
        NAME bake_order_${name}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
                ${BAKE_FIXTURES}/expected/${name} --file ${BAKE_ORDER}/${name}
    )
    set_tests_properties(bake_order_${name} PROPERTIES LABELS importers FIXTURES_REQUIRED bake_order)
endforeach()

# import_encoded_sources: the sources of test/fixtures/importers/encodings/sources/<encoding>, kept there as
# UTF-8, written in their encoding; import_encoded: import_datasets on them; import_encoded_<dataset>: each
# dataset it writes, in UTF-8 (test/fixtures/importers/encodings/expected)
set(IMPORT_ENCODED_SOURCES ${CMAKE_CURRENT_BINARY_DIR}/import_encoded_sources)
add_test(
    NAME import_encoded_sources
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/encode_fixtures.py
            ${IMPORT_ENCODINGS}/sources ${IMPORT_ENCODED_SOURCES}
)
set_tests_properties(import_encoded_sources PROPERTIES
    LABELS importers FIXTURES_SETUP import_encoded_sources
)
set(IMPORT_ENCODED ${CMAKE_CURRENT_BINARY_DIR}/import_encoded)
add_import_clear_test(import_encoded ${IMPORT_ENCODED} importers)
file(GLOB encoded_datasets CONFIGURE_DEPENDS ${IMPORT_ENCODINGS}/expected/*)
set(encoded_names)
foreach(expected ${encoded_datasets})
    get_filename_component(dataset ${expected} NAME)
    list(APPEND encoded_names ${dataset})
    add_test(
        NAME import_encoded_${dataset}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
                ${expected} --file ${IMPORT_ENCODED}/${dataset}
    )
    set_tests_properties(import_encoded_${dataset} PROPERTIES
        LABELS importers FIXTURES_REQUIRED import_encoded
    )
endforeach()
add_test(
    NAME import_encoded
    COMMAND import_datasets ${IMPORT_ENCODED_SOURCES} ${IMPORT_ENCODED} ${encoded_names}
)
set_tests_properties(import_encoded PROPERTIES
    LABELS importers
    FIXTURES_REQUIRED "import_encoded_sources;import_encoded_clear"
    FIXTURES_SETUP import_encoded
)

# import_refuses_<name>: import_datasets stops at a source it can't take, and says why
function(add_import_refusal_test name expected data dataset)
    add_test(
        NAME import_refuses_${name}
        COMMAND import_datasets ${data} ${CMAKE_CURRENT_BINARY_DIR}/import_refuses_${name} ${dataset}
    )
    set_tests_properties(import_refuses_${name} PROPERTIES
        LABELS importers
        PASS_REGULAR_EXPRESSION "${expected}"
    )
endfunction()

set(IMPORT_REFUSED ${FIXTURES}/importers/refused)
add_import_refusal_test(
    word "SINGLE.TXT: line 2: '_spc_' can't be a word" ${IMPORT_REFUSED}/word moby-word-single
)
# a spelling with a control code; its source is written here, so that no file of the repository holds one
set(IMPORT_CONTROL_CODE ${CMAKE_CURRENT_BINARY_DIR}/import_control_code_source)
file(WRITE ${IMPORT_CONTROL_CODE}/3201/files/SINGLE.TXT "fine\nta\tb\n")
add_import_refusal_test(
    control_code "SINGLE.TXT: line 2: a spelling with a control code can't be a word"
    ${IMPORT_CONTROL_CODE} moby-word-single
)
add_import_refusal_test(line "line 2 has no backslash" ${IMPORT_REFUSED}/line moby-part-of-speech)
# the encoded sources hold a SINGLE.TXT in Mac Roman, and its importer states no encoding
add_import_refusal_test(
    encoding "SINGLE.TXT: line 2 isn't UTF-8" ${IMPORT_ENCODED_SOURCES} moby-word-single
)
set_tests_properties(import_refuses_encoding PROPERTIES FIXTURES_REQUIRED import_encoded_sources)
add_import_refusal_test(missing_file "cannot read .*NAMES.TXT" ${IMPORT_REFUSED}/word moby-word-names)
add_import_refusal_test(dataset "unknown dataset: nope" ${READER_DATA} nope)

# import_refuses_no_importers: import_datasets with no importer linked says so. A static library would
# leave every importer out, since nothing refers to an importer's object
add_executable(import_datasets_bare
    ${IMPORTERS_SRC}/import_datasets.cpp ${IMPORTERS_SRC}/dataset.cpp ${IMPORTERS_SRC}/encoding.cpp
    ${IMPORTERS_SRC}/Lines.cpp
)
target_include_directories(import_datasets_bare PRIVATE
    ${IMPORTERS_SRC}
    ${MATCHMAKER_ROOT}/data_reader/include
)
target_compile_options(import_datasets_bare PRIVATE -Wall -Werror -Wextra)
target_link_libraries(import_datasets_bare matchablemaker_for_tests)
add_test(
    NAME import_refuses_no_importers
    COMMAND import_datasets_bare ${READER_DATA} ${CMAKE_CURRENT_BINARY_DIR}/import_refuses_no_importers
)
set_tests_properties(import_refuses_no_importers PROPERTIES
    LABELS importers
    PASS_REGULAR_EXPRESSION "no importer is linked"
)

# import_order, import_usage: import_datasets writes and lists the datasets in the order of their names
add_test(NAME import_order COMMAND import_datasets ${READER_DATA} ${CMAKE_CURRENT_BINARY_DIR}/import_order)
set_tests_properties(import_order PROPERTIES
    LABELS importers
    PASS_REGULAR_EXPRESSION "crumbs-hint-definitions: [^\n]*\ncrumbs-hints: "
)
add_test(NAME import_usage COMMAND import_datasets)
set_tests_properties(import_usage PROPERTIES
    LABELS importers
    PASS_REGULAR_EXPRESSION "any of: crumbs-hint-definitions crumbs-hints "
)

# import_round_trips: each dataset loads and saves back byte for byte, in its text, through a header and
# through the loader of datasets, and declares every word it links
add_executable(import_check import_check.cpp)
target_link_libraries(import_check importers)
add_test(
    NAME import_round_trips
    COMMAND import_check ${IMPORT_FIXTURE} ${CMAKE_CURRENT_BINARY_DIR}/import_round_trips
)
set_tests_properties(import_round_trips PROPERTIES LABELS importers FIXTURES_REQUIRED bake_fixture)

# import_full, bake_full, import_full_round_trips: the same over all of data_reader/data. bake_full says
# what it baked and nothing more: moby-word-compound-fixed holds the 256,772 words of its parent less the
# six it corrects
add_import_clear_test(import_full ${IMPORT_FULL} full_data)
add_test(NAME import_full COMMAND import_datasets ${FULL_DATA} ${IMPORT_FULL})
set_tests_properties(import_full PROPERTIES
    LABELS full_data FIXTURES_REQUIRED "full_data;import_full_clear" FIXTURES_SETUP import_full
)
add_test(NAME bake_full COMMAND bake_datasets ${FULL_DATA} ${IMPORT_FULL} ${BASESPECS}/all)
string(CONCAT baked_full
    "^moby-word-compound-fixed: 256766 words, 0 synonyms, 0 antonyms\n"
    "shtroizel: 2 words, 0 synonyms, 0 antonyms\n$"
)
set_tests_properties(bake_full PROPERTIES
    LABELS full_data FIXTURES_REQUIRED "full_data;import_full" FIXTURES_SETUP bake_full
    PASS_REGULAR_EXPRESSION "${baked_full}"
)
add_test(
    NAME import_full_round_trips
    COMMAND import_check ${IMPORT_FULL} ${CMAKE_CURRENT_BINARY_DIR}/import_full_round_trips
)
set_tests_properties(import_full_round_trips PROPERTIES LABELS full_data FIXTURES_REQUIRED bake_full)



# the build scripts take each long option that has a value in its --name=value form. build_and_install.py
# reads its own options and hands every other argument to the program it builds, which reads them when it
# bakes a library and refuses what it doesn't have. The tests of those start the program that
# options_root_program builds into OPTIONS_ROOT, further down, and keep the names they had when the script
# read every option
get_filename_component(REPOSITORY ${MATCHMAKER_ROOT}/.. ABSOLUTE)
set(BUILD_AND_INSTALL ${REPOSITORY}/scripts/build_and_install.py)
set(OPTIONS_ROOT ${CMAKE_CURRENT_BINARY_DIR}/options_root)
set(BAKING_PROGRAM ${OPTIONS_ROOT}/bin/matchmaker)
# add_program_test(<name> <argument>...): starts that program with the arguments
function(add_program_test name)
    add_test(NAME ${name} COMMAND ${BAKING_PROGRAM} ${ARGN})
    set_tests_properties(${name} PROPERTIES LABELS options FIXTURES_REQUIRED options_root TIMEOUT 60)
endfunction()
# add_program_refuses_test(<name> <argument>...): the program names the first argument, which is none of
# its options, in its first line
function(add_program_refuses_test name argument)
    add_program_test(options_refuse_${name} ${argument} ${ARGN} -h)
    set_tests_properties(options_refuse_${name} PROPERTIES
        PASS_REGULAR_EXPRESSION "^invalid argument: ${argument}\n"
    )
endfunction()
include(ProcessorCount)
ProcessorCount(processor_count)
if (processor_count EQUAL 0)
    set(processor_count 1)
endif()
set(MINI_BUILD_JOBS ${processor_count} CACHE STRING "-j for each mini build (default: the processor count)")
# the program a test builds into a root has neither its terminal windows nor its window, so the tests
# need neither ncurses nor FLTK
set(SHELL_PROGRAM
    -Dncurses=OFF -Dfltk=OFF -DCMAKE_DISABLE_FIND_PACKAGE_Curses=ON -DCMAKE_DISABLE_FIND_PACKAGE_FLTK=ON
)
# the root of each run that has to stop before it builds: a script that went on would make it here
set(REFUSED_ROOT ${CMAKE_CURRENT_BINARY_DIR}/refused_root)
add_test(
    NAME options_long_values
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} --jobs=2 --debug
            --time-compiles=t --linker=lld --leaf-budget=10 --array-budget=100 --array-form=text
            --system-compiler --bake=q --root=r --skip-tests --fill=f --export -h
)
# options_long_values_program: the program takes each long option of a bake
add_program_test(options_long_values_program --jobs=2 --debug
    --time-compiles=t --linker=lld --leaf-budget=10 --array-budget=100 --array-form=text
    --system-compiler --bake=q --fill=${FIXTURES} --tests=t --export --incremental --fresh-data -h
)
# options_usage_bake: the program's usage lists a bake's options
add_program_test(options_usage_bake -h)
set_tests_properties(options_usage_bake PROPERTIES
    PASS_REGULAR_EXPRESSION
        "--fill=<folder>.*--bake=<base>.*-r, --incremental.*--test\\[=<which>\\].*--time-compiles=<file>"
)
# options_usage_moved: the usage of -r says what comes first in a root that was moved
add_program_test(options_usage_moved -h)
set_tests_properties(options_usage_moved PROPERTIES
    PASS_REGULAR_EXPRESSION "-r, --incremental.*in a root that was moved.*-f, --fresh-data"
)
# options_usage_slot: the usage of --bake says that a bake removes what its slot held
add_program_test(options_usage_slot -h)
set_tests_properties(options_usage_slot PROPERTIES
    PASS_REGULAR_EXPRESSION "--bake=<base>.*what that slot held is removed first.*-r, --incremental"
)
# options_refuse_briefly: a refusal names the argument and leaves a bake's options to -h
add_program_refuses_test(briefly --no-such-option)
set_tests_properties(options_refuse_briefly PROPERTIES FAIL_REGULAR_EXPRESSION "--leaf-budget")
# options_bake_refuses_path: --bake takes the name of a basespec of the root's data, and a path is none.
# The script, which looks at the name before it builds anything, says the same
add_program_test(options_bake_refuses_path --bake=basespecs/q -h)
add_test(
    NAME options_bake_refuses_path_script
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -S --root=${REFUSED_ROOT} --bake=basespecs/q
)
set_tests_properties(options_bake_refuses_path_script PROPERTIES LABELS options)
set_tests_properties(options_bake_refuses_path options_bake_refuses_path_script PROPERTIES
    PASS_REGULAR_EXPRESSION
        "^--bake takes the name of a basespec, a file of <root>/data/basespecs: basespecs/q is no name\n"
)
add_test(
    NAME options_long_values_reader
    COMMAND ${Python3_EXECUTABLE} ${MATCHMAKER_ROOT}/data_reader/scripts/build_and_install.py
            --build-dir=b --install-dir=i --matchable-dir=m --jobs=2 --incremental --data-dir=d -h
)
# options_incremental_names: the program takes the long names of -r and -f
add_program_test(options_incremental_names --incremental --fresh-data -h)
add_program_refuses_test(m -m)
add_program_test(options_time_compiles_needs_file --time-compiles)
set_tests_properties(options_time_compiles_needs_file PROPERTIES
    PASS_REGULAR_EXPRESSION "^invalid argument: --time-compiles\n"
)
add_program_test(options_linker_needs_name --linker)
set_tests_properties(options_linker_needs_name PROPERTIES
    PASS_REGULAR_EXPRESSION "^invalid argument: --linker\n"
)
add_program_test(options_leaf_budget_needs_number --leaf-budget=ten -h)
set_tests_properties(options_leaf_budget_needs_number PROPERTIES
    PASS_REGULAR_EXPRESSION "^--leaf-budget must be a whole number of at least 1"
)
add_program_test(options_array_budget_needs_number --array-budget=0 -h)
set_tests_properties(options_array_budget_needs_number PROPERTIES
    PASS_REGULAR_EXPRESSION "^--array-budget must be a whole number of at least 1"
)
add_program_test(options_array_form_needs_form --array-form=asm -h)
set_tests_properties(options_array_form_needs_form PROPERTIES
    PASS_REGULAR_EXPRESSION "^--array-form must be binary or text"
)
# options_refuse_<option>: the option that kept the leaves, the options a base replaced, the one that
# built a library per leaf, the earlier long names of -r and -f, and the one that named a toolchain
# outside the root
add_program_refuses_test(retain_leaves --retain_leaves)
add_program_refuses_test(q -q)
add_program_refuses_test(toolchain --toolchain=t)
add_program_refuses_test(long_q --q)
add_program_refuses_test(dictionary --dictionary=all)
add_program_refuses_test(books --books=all)
add_program_refuses_test(a -a)
add_program_refuses_test(atomic_libs --atomic_libs)
add_program_refuses_test(retain --retain)
add_program_refuses_test(force_stage_1 --force_stage_1)
add_program_test(options_bake_needs_name --bake)
set_tests_properties(options_bake_needs_name PROPERTIES
    PASS_REGULAR_EXPRESSION "^invalid argument: --bake\n"
)
# options_bake_refuses_no_basespec: the script looks for the basespec before it builds anything, in the root's
# data and in the data a fill brings, and names the basespecs that come with matchmaker. The program's own
# refusal, after a fill, is fill_no_basespec
add_test(
    NAME options_bake_refuses_no_basespec
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -S --root=${REFUSED_ROOT} --bake=quick
)
set_tests_properties(options_bake_refuses_no_basespec PROPERTIES
    LABELS options
    PASS_REGULAR_EXPRESSION
        "^no basespec quick in ${REFUSED_ROOT}/data/basespecs or in [^\n]*/data_reader/data/basespecs\n.*: all, q\n"
)
# options_bake_refuses_no_basespec_filled: the data a fill brings is that of the last --fill among the
# arguments the script hands over, and the script looks for the basespec there
add_test(
    NAME options_bake_refuses_no_basespec_filled
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -S --root=${REFUSED_ROOT} --bake=quick
            --fill=${CMAKE_CURRENT_BINARY_DIR} --fill=${FIXTURES}
)
set_tests_properties(options_bake_refuses_no_basespec_filled PROPERTIES
    LABELS options
    PASS_REGULAR_EXPRESSION "^no basespec quick in ${REFUSED_ROOT}/data/basespecs or in ${FIXTURES}/basespecs\n"
)
# options_incremental_needs_bake_<option>: -r and -f go on with the build of the base --bake names, and
# the script and the program refuse them without it. A program that took one would build, so each test
# has a minute
foreach(option r f)
    add_test(
        NAME options_incremental_needs_bake_${option}_script
        COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -S --root=${REFUSED_ROOT} -${option}
    )
    set_tests_properties(options_incremental_needs_bake_${option}_script PROPERTIES
        LABELS options
        PASS_REGULAR_EXPRESSION "^-${option} is for building a library: --bake=<base> asks for one\n"
    )
endforeach()
add_program_test(options_incremental_needs_bake_r -r -S)
set_tests_properties(options_incremental_needs_bake_r PROPERTIES
    PASS_REGULAR_EXPRESSION "^--incremental is for building a library: --bake=<base> asks for one\n"
)
add_program_test(options_incremental_needs_bake_f -f -S)
set_tests_properties(options_incremental_needs_bake_f PROPERTIES
    PASS_REGULAR_EXPRESSION "^--fresh-data is for building a library: --bake=<base> asks for one\n"
)
# options_jobs_needs_number: the script reads -j for the toolchain and the program, and the program reads
# it again for a bake
add_program_test(options_jobs_needs_number_program --jobs=many -h)
set_tests_properties(options_jobs_needs_number_program PROPERTIES
    PASS_REGULAR_EXPRESSION "^--jobs must be a whole number of at least 1"
)
# what the program says of a bake's options before it builds anything: one that asks for no library, a
# program the system compiler built asked to bake with a toolchain, and a bake with no data
add_program_test(options_bake_needs_asking --export)
set_tests_properties(options_bake_needs_asking PROPERTIES
    PASS_REGULAR_EXPRESSION "^--export is for building a library: --bake=<base> asks for one\n"
)
add_program_test(options_bake_needs_toolchain --bake=q)
set_tests_properties(options_bake_needs_toolchain PROPERTIES
    PASS_REGULAR_EXPRESSION "^this program was built by the system's compiler"
)
# options_refuse_data_dir: the data's folder is the root's, and a fill's origin is named with --fill
add_program_refuses_test(data_dir --data-dir=d)
# options_refuse_<option>: the options a root's bases replaced, which named a base's file, its build
# directory and its install directory
add_program_refuses_test(base --base=q)
add_program_refuses_test(build_dir --build-dir=b)
add_program_refuses_test(b -b)
add_program_refuses_test(install_dir --install-dir=i)
add_program_refuses_test(i -i)
add_test(
    NAME options_jobs_needs_number
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} --jobs=many --root=${REFUSED_ROOT}
)
set_tests_properties(options_jobs_needs_number PROPERTIES
    LABELS options
    PASS_REGULAR_EXPRESSION "^--jobs must be a whole number of at least 1"
)

add_test(NAME options_root_needs_folder COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} --root)
set_tests_properties(options_root_needs_folder PROPERTIES
    LABELS options
    PASS_REGULAR_EXPRESSION "^option --root requires argument"
)
# the usage names the root's option, the default root of the tree the script lies in, and the option that
# reaches the program's cmake
add_test(NAME options_usage_root COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -h)
set_tests_properties(options_usage_root PROPERTIES
    LABELS options
    PASS_REGULAR_EXPRESSION "--root=<folder>.*/shtroizel.*<root>/bin/matchmaker.*-D<name>=<value>"
)
# and that a root can be moved
add_test(NAME options_usage_root_moved COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -h)
set_tests_properties(options_usage_root_moved PROPERTIES
    LABELS options
    PASS_REGULAR_EXPRESSION "--root=<folder>.*a root can be moved.*-D<name>=<value>"
)
# and that a program another source tree built is built again
add_test(NAME options_usage_root_tree COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -h)
set_tests_properties(options_usage_root_tree PROPERTIES
    LABELS options
    PASS_REGULAR_EXPRESSION "--root=<folder>.*another source tree built.*-D<name>=<value>"
)
# version: the program and the library name one version, which is above the changelog's last release
# while the changelog lists something removed since (version_check.py)
add_test(
    NAME version
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/version_check.py ${REPOSITORY}
)

# root_<scenario>: the root build_and_install.py builds into, which its first line names and says why:
# the user's for a main worktree, for a release and for a submodule, one of its own for a linked
# worktree, and the one --root names. A root that can't be written stops the script before it builds
# anything (root_check.py)
foreach(scenario main release submodule linked named relative empty locked read_only file toolchain)
    add_test(
        NAME root_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/root_check.py ${BUILD_AND_INSTALL}
                ${CMAKE_CURRENT_BINARY_DIR}/root_${scenario} ${scenario}
    )
    set_tests_properties(root_${scenario} PROPERTIES LABELS root SKIP_RETURN_CODE 77 TIMEOUT 120)
endforeach()

# options_root: a root that holds the program, built by the system compiler, for the tests of what the
# script says once the program is built and of the options the program reads. options_root_program
# builds it, with no library asked for, and the script says where the program is. options_root_starts
# starts that program, and options_root_defines finds no terminal windows among its options, the -D having
# reached its cmake
add_test(
    NAME options_root_program
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -S -j ${MINI_BUILD_JOBS} --root=${OPTIONS_ROOT}
            ${SHELL_PROGRAM}
)
set_tests_properties(options_root_program PROPERTIES
    LABELS root FIXTURES_SETUP options_root TIMEOUT 1800
    PASS_REGULAR_EXPRESSION "\nthe program is built: ${OPTIONS_ROOT}/bin/matchmaker\n"
)
add_test(NAME options_root_starts COMMAND ${OPTIONS_ROOT}/bin/matchmaker -n -c zzzzzz)
set_tests_properties(options_root_starts PROPERTIES PASS_REGULAR_EXPRESSION "zzzzzz")
add_test(NAME options_root_defines COMMAND ${OPTIONS_ROOT}/bin/matchmaker -h)
set_tests_properties(options_root_defines PROPERTIES
    PASS_REGULAR_EXPRESSION "--shell-only" FAIL_REGULAR_EXPRESSION "--tui-only"
)
set_tests_properties(options_root_starts options_root_defines PROPERTIES
    LABELS root FIXTURES_REQUIRED options_root TIMEOUT 60
)
# options_root_tests: the script's install put the root's tests into that root, and the program runs them
# there: every one runs and passes. options_root_tests_listed: the program lists them with their labels
add_test(NAME options_root_tests COMMAND ${OPTIONS_ROOT}/bin/matchmaker --test -j ${MINI_BUILD_JOBS})
set_tests_properties(options_root_tests PROPERTIES TIMEOUT 1800 RESOURCE_LOCK options_root)
add_test(NAME options_root_tests_listed COMMAND ${OPTIONS_ROOT}/bin/matchmaker --tests)
set_tests_properties(options_root_tests_listed PROPERTIES
    TIMEOUT 60 PASS_REGULAR_EXPRESSION "(^|\n)test_pass +tests\n"
)
set_tests_properties(options_root_tests options_root_tests_listed PROPERTIES
    LABELS root FIXTURES_REQUIRED options_root
)


# unread_<scenario>: with no library asked for the script starts no program, and it refuses an argument
# it doesn't read itself before it builds anything (unread_check.py)
foreach(scenario mistyped several fill alone)
    add_test(
        NAME unread_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/unread_check.py ${BUILD_AND_INSTALL}
                ${CMAKE_CURRENT_BINARY_DIR}/unread_${scenario} ${scenario}
    )
    set_tests_properties(unread_${scenario} PROPERTIES LABELS options TIMEOUT 120)
endforeach()
# options_usage_unread: the usage says so
add_test(NAME options_usage_unread COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -h)
set_tests_properties(options_usage_unread PROPERTIES
    LABELS options
    PASS_REGULAR_EXPRESSION "without --bake=<base> the script starts no program and stops at such an"
)

# handover_<scenario>: the script names the arguments it hands to the program before it makes the
# toolchain whole, the tests of its tree among them unless -s (handover_check.py)
foreach(scenario tests skipped)
    add_test(
        NAME handover_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/handover_check.py ${BUILD_AND_INSTALL}
                ${CMAKE_CURRENT_BINARY_DIR}/handover_${scenario} ${scenario}
    )
    set_tests_properties(handover_${scenario} PROPERTIES LABELS options SKIP_RETURN_CODE 77 TIMEOUT 120)
endforeach()

# own_argument_<scenario>: the script reads each option as an argument of its own, as the program does,
# and refuses an argument of one hyphen and several letters before it builds anything; a letter keeps
# its value at once (own_argument_check.py)
foreach(scenario bake_letters bake_then_own own_then_bake own_letters letter_then_valued no_bake word
                 value_at_once value_next define_at_once)
    add_test(
        NAME own_argument_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/own_argument_check.py ${BUILD_AND_INSTALL}
                ${CMAKE_CURRENT_BINARY_DIR}/own_argument_${scenario} ${scenario}
    )
    set_tests_properties(own_argument_${scenario} PROPERTIES LABELS options TIMEOUT 120)
endforeach()
# options_usage_own_argument: the usage says so
add_test(NAME options_usage_own_argument COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -h)
set_tests_properties(options_usage_own_argument PROPERTIES
    LABELS options
    PASS_REGULAR_EXPRESSION "each option is an argument of its own: -r -f.*-j14"
)

# fill_<scenario>: the program fills its root's data from the folder --fill names, a file where its bytes
# differ and a basespec where the root has none of that name, and a bake reads the root's data alone: the
# basespec it is asked for from there, and with -r the one its build directory keeps (fill_check.py).
# options_bake_needs_data is the scenario of a bake in a root with no data
foreach(scenario whole again changed own_kept basespec_kept last_one refuses_missing refuses_file no_root
                 then_bakes no_basespec kept_basespec)
    add_test(
        NAME fill_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/fill_check.py ${BAKING_PROGRAM}
                ${CMAKE_CURRENT_BINARY_DIR}/fill_${scenario} ${scenario} ${BASESPECS}/q
    )
endforeach()
add_test(
    NAME options_bake_needs_data
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/fill_check.py ${BAKING_PROGRAM}
            ${CMAKE_CURRENT_BINARY_DIR}/options_bake_needs_data bake_needs_data ${BASESPECS}/q
)
set_tests_properties(
    fill_whole fill_again fill_changed fill_own_kept fill_basespec_kept fill_last_one fill_refuses_missing
    fill_refuses_file fill_no_root fill_then_bakes fill_no_basespec fill_kept_basespec options_bake_needs_data
    PROPERTIES LABELS options FIXTURES_REQUIRED options_root TIMEOUT 120
)

# tests_before_<scenario>: the program builds and runs the tests it is given before it builds a library
# from nothing, each but those labeled mini_build, and builds nothing of the library when one fails
# (tests_before_check.py)
foreach(scenario passing failing)
    add_test(
        NAME tests_before_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests_before_check.py ${BAKING_PROGRAM}
                ${CMAKE_CURRENT_BINARY_DIR}/tests_before_${scenario} ${FIXTURES}/tests_before/${scenario}
                ${BASESPECS}/q ${READER_DATA} ${scenario}
    )
    set_tests_properties(tests_before_${scenario} PROPERTIES
        LABELS options FIXTURES_REQUIRED options_root TIMEOUT 300
    )
endforeach()

# matchable_tests_<scenario>: a bake from nothing builds matchable with its tests from the source the
# program carries, installs them beside it in the base's build directory and runs them there. With all
# passing it goes on to the data reader; with one failing, in a program built from a copy of this tree
# that holds a failing test, it names the test, stops and bakes nothing (matchable_tests_check.py). Each
# builds matchable, so they are labeled mini_build, which the tests a bake is given leave out
foreach(scenario passing failing)
    set(tree_copy "")
    if (scenario STREQUAL failing)
        set(tree_copy ${CMAKE_COMMAND} ${CMAKE_GENERATOR} ${REPOSITORY})
    endif()
    add_test(
        NAME matchable_tests_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/matchable_tests_check.py ${BAKING_PROGRAM}
                ${CMAKE_CURRENT_BINARY_DIR}/matchable_tests_${scenario} ${BASESPECS}/q ${READER_DATA}
                ${MINI_BUILD_JOBS} ${scenario} ${tree_copy}
    )
    set_tests_properties(matchable_tests_${scenario} PROPERTIES
        LABELS mini_build FIXTURES_REQUIRED options_root TIMEOUT 1800
    )
endforeach()

# no_basespec_refuses_<option>_<scenario>: the program with --bake=<base> and -r, or -f, stops at a build
# directory that keeps no basespec, one that holds a workspace alone or one that isn't there, and says that
# --bake=<base> alone builds from nothing
foreach(option r f)
    foreach(scenario there missing)
        add_test(
            NAME no_basespec_refuses_${option}_${scenario}
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/no_basespec_check.py
                    ${BAKING_PROGRAM}
                    ${CMAKE_CURRENT_BINARY_DIR}/no_basespec_refuses_${option}_${scenario} ${scenario}
                    -${option}
        )
        set_tests_properties(no_basespec_refuses_${option}_${scenario} PROPERTIES
            LABELS options FIXTURES_REQUIRED options_root
        )
    endforeach()
endforeach()

# program_alone_<scenario>: build_and_install.py without --bake builds the program and stops: it says
# where the program is, that --bake=<base> builds a library, and names the basespecs of
# data_reader/data/basespecs, and a base's folder that is there stays as it was
foreach(scenario there missing)
    add_test(
        NAME program_alone_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/program_alone_check.py
                ${BUILD_AND_INSTALL} ${OPTIONS_ROOT} ${CMAKE_CURRENT_BINARY_DIR}/program_alone_${scenario}
                ${scenario}
    )
    set_tests_properties(program_alone_${scenario} PROPERTIES
        LABELS options FIXTURES_REQUIRED options_root RESOURCE_LOCK options_root
    )
endforeach()

# fresh_start_<scenario>: a build from nothing says that it removes the build directory that is there,
# and that -r goes on with it, before it removes it; with none there it has nothing to say
foreach(scenario there missing)
    add_test(
        NAME fresh_start_${scenario}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/fresh_start_check.py
                ${BUILD_AND_INSTALL} ${OPTIONS_ROOT} ${scenario}
    )
    set_tests_properties(fresh_start_${scenario} PROPERTIES
        LABELS options FIXTURES_REQUIRED options_root RESOURCE_LOCK options_root
    )
endforeach()

# toolchain: build_toolchain.py names its directory in the root's toolchain folder, and refuses a source
# release that isn't the pinned one before building anything. toolchain_place checks that the root's
# folder is the one place a toolchain goes to (toolchain_place_check.py)
set(BUILD_TOOLCHAIN ${REPOSITORY}/scripts/build_toolchain.py)
set(TOOLCHAIN_ROOT ${CMAKE_CURRENT_BINARY_DIR}/toolchain_root)
add_test(
    NAME toolchain_long_values
    COMMAND ${Python3_EXECUTABLE} ${BUILD_TOOLCHAIN} --jobs=2 --tarball=t --print-dir --root=r -h
)
add_test(
    NAME toolchain_print_dir
    COMMAND ${Python3_EXECUTABLE} ${BUILD_TOOLCHAIN} -p --root=${TOOLCHAIN_ROOT}
)
add_test(
    NAME toolchain_tarball_needs_file
    COMMAND ${Python3_EXECUTABLE} ${BUILD_TOOLCHAIN} --tarball=${CMAKE_CURRENT_BINARY_DIR}/no_such_file
            --root=${TOOLCHAIN_ROOT}
)
add_test(
    NAME toolchain_refuses_other_source
    COMMAND ${Python3_EXECUTABLE} ${BUILD_TOOLCHAIN} --tarball=${CMAKE_CURRENT_LIST_FILE}
            --root=${TOOLCHAIN_ROOT}
)
add_test(NAME toolchain_root_needs_folder COMMAND ${Python3_EXECUTABLE} ${BUILD_TOOLCHAIN} --root= -p)
add_test(
    NAME toolchain_place
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/toolchain_place_check.py ${BUILD_TOOLCHAIN}
            ${CMAKE_CURRENT_BINARY_DIR}/toolchain_place
)
set_tests_properties(toolchain_long_values toolchain_print_dir toolchain_tarball_needs_file
    toolchain_refuses_other_source toolchain_root_needs_folder toolchain_place
    PROPERTIES LABELS toolchain
)
set_tests_properties(toolchain_print_dir PROPERTIES
    PASS_REGULAR_EXPRESSION "^${TOOLCHAIN_ROOT}/toolchain/llvm-[0-9.]+-[0-9a-f]+\n$"
)
set_tests_properties(toolchain_root_needs_folder PROPERTIES
    PASS_REGULAR_EXPRESSION "^--root must name a folder"
)

# options_refuse_<script>_<option>: a long option is spelled with hyphens, and each script that takes long
# options refuses the spelling with an underscore that an option of its had; of build_and_install.py's,
# the program refuses each. generator_long_values: the generating script takes its long options with
# their values, as the others' long_values tests check of theirs
function(add_underscore_gone_tests script_name script)
    foreach(option ${ARGN})
        string(REGEX REPLACE "=.*" "" name ${option})
        add_test(
            NAME options_refuse_${script_name}_${name}
            COMMAND ${Python3_EXECUTABLE} ${script} --${option} -h
        )
        set_tests_properties(options_refuse_${script_name}_${name} PROPERTIES
            LABELS options
            PASS_REGULAR_EXPRESSION "^option --${name} not recognized"
        )
    endforeach()
endfunction()
foreach(option build_dir=b install_dir=i fresh_data skip_tests data_dir=d time_compiles=t leaf_budget=10
        array_budget=100 array_form=text system_compiler)
    string(REGEX REPLACE "=.*" "" name ${option})
    add_program_refuses_test(build_${name} --${option})
endforeach()
add_underscore_gone_tests(reader ${MATCHMAKER_ROOT}/data_reader/scripts/build_and_install.py
    build_dir=b install_dir=i matchable_dir=m
)
add_underscore_gone_tests(toolchain ${BUILD_TOOLCHAIN} print_dir)
add_underscore_gone_tests(generator ${MATCHMAKER_ROOT}/scripts/generate_code.py workspace_root=w tree_only)
add_test(
    NAME generator_long_values
    COMMAND ${Python3_EXECUTABLE} ${MATCHMAKER_ROOT}/scripts/generate_code.py --workspace-root=w
            --leaves=l --tree-only -h
)
set_tests_properties(generator_long_values PROPERTIES LABELS options)
set_tests_properties(toolchain_tarball_needs_file PROPERTIES
    PASS_REGULAR_EXPRESSION "^--tarball must name the LLVM source release: no "
)
set_tests_properties(toolchain_refuses_other_source PROPERTIES
    PASS_REGULAR_EXPRESSION "CMakeLists.txt is not the pinned LLVM release"
)

# link: the linker choice and the pool that keeps leaf library links within the machine's memory, a linker
# the compiler can't use, and the warning for a library whose loaded sections grow too large
add_test(
    NAME link_refuses_unknown
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_CURRENT_SOURCE_DIR}/linker_check
            -B ${CMAKE_CURRENT_BINARY_DIR}/linker_check -DMATCHMAKER_ROOT=${MATCHMAKER_ROOT}
            -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER} -DMM_LINKER=no_such_linker
)
set_tests_properties(link_refuses_unknown PROPERTIES
    LABELS link
    PASS_REGULAR_EXPRESSION "can't link with -fuse-ld=no_such_linker \\(MM_LINKER\\)"
)
add_test(
    NAME link_pool
    COMMAND ${CMAKE_COMMAND} -DMATCHMAKER_ROOT=${MATCHMAKER_ROOT}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/link_pool_check.cmake
)
find_program(SIZE_TOOL NAMES size llvm-size)
add_test(
    NAME link_size_warns
    COMMAND ${CMAKE_COMMAND} -DLIB=$<TARGET_FILE:array_cuts_check> -DLIMIT=1 -DSIZE=${SIZE_TOOL}
            -P ${MATCHMAKER_ROOT}/workspace_common/check_lib_size.cmake
)
add_test(
    NAME link_size_quiet
    COMMAND ${CMAKE_COMMAND} -DLIB=$<TARGET_FILE:array_cuts_check> -DLIMIT=1000000000 -DSIZE=${SIZE_TOOL}
            -P ${MATCHMAKER_ROOT}/workspace_common/check_lib_size.cmake
)
set_tests_properties(link_pool link_size_warns link_size_quiet PROPERTIES LABELS link)

# array_form: the configure takes the binary form where the compiler assembles .incbin, and the text form.
# It stops for another form, for the binary form where __ELF__ is undefined (a target without the ELF
# directives), and for a workspace the reader wrote in the other form (a workspace without a record of
# its form holds text)
set(ARRAY_FORM_RECORDS ${CMAKE_CURRENT_BINARY_DIR}/array_form_records)
file(WRITE ${ARRAY_FORM_RECORDS}/binary "binary\n")
file(WRITE ${ARRAY_FORM_RECORDS}/text "text\n")
# cmake wraps the lines of an error, so a space in expected matches a line break too
function(add_array_form_test name form expected)
    add_test(
        NAME array_form_${name}
        COMMAND ${CMAKE_COMMAND} -S ${CMAKE_CURRENT_SOURCE_DIR}/array_form_check
                -B ${CMAKE_CURRENT_BINARY_DIR}/array_form_${name} -DMATCHMAKER_ROOT=${MATCHMAKER_ROOT}
                -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER} -DARRAY_FORM=${form} ${ARGN}
    )
    string(REPLACE " " "[ \n]+" expected "${expected}")
    set_tests_properties(array_form_${name} PROPERTIES
        LABELS array_form
        PASS_REGULAR_EXPRESSION "${expected}"
    )
endfunction()
add_array_form_test(binary binary "array form: ok")
add_array_form_test(text text "array form: ok")
add_array_form_test(refuses_unknown asm "ARRAY_FORM must be binary or text, not asm")
add_array_form_test(needs_incbin binary
    "can't compile the generated arrays in binary form \\(\\.incbin\\): build with --array-form=text"
    -DCMAKE_CXX_FLAGS=-U__ELF__
)
add_array_form_test(record_same binary "array form: ok" -DRECORD=${ARRAY_FORM_RECORDS}/binary)
add_array_form_test(record_other text
    "the data reader wrote the generated arrays in binary form, not text: run it again with -f"
    -DRECORD=${ARRAY_FORM_RECORDS}/binary
)
add_array_form_test(no_record binary
    "the data reader wrote the generated arrays in text form, not binary: run it again with -f"
    -DRECORD=${ARRAY_FORM_RECORDS}/none
)
add_array_form_test(no_record_text text "array form: ok" -DRECORD=${ARRAY_FORM_RECORDS}/none)

set_tests_properties(link_size_warns PROPERTIES
    PASS_REGULAR_EXPRESSION "array_cuts_check loads [0-9]+ bytes"
)
set_tests_properties(link_size_quiet PROPERTIES FAIL_REGULAR_EXPRESSION "loads")

# time_compiles: scripts/time_compile.py, the compiler launcher behind build_and_install.py --time-compiles
add_test(
    NAME time_compile
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/time_compile_check.py
            ${MATCHMAKER_ROOT}/scripts/time_compile.py ${CMAKE_CXX_COMPILER}
            ${CMAKE_CURRENT_BINARY_DIR}/time_compile
)
set_tests_properties(time_compile PROPERTIES LABELS time_compiles)
add_program_refuses_test(memory_usage_limit --memory_usage_limit)
set_tests_properties(options_long_values options_long_values_reader
    PROPERTIES LABELS options
)




# order: order.py sorts fixtures/order/words by each rule as fixtures/order/<rule> shows
# (bytes matches LC_ALL=C sort), check passes only sorted lines, and matchmaker's word order
# (word_order.h) sorts the ASCII words as order.py's folded rule does (Unicode folding comes later)
set(ORDER_FIXTURES ${FIXTURES}/order)
foreach(rule today bytes folded)
    add_test(
        NAME order_sort_${rule}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
                ${ORDER_FIXTURES}/${rule}
                ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/order.py
                sort ${rule} ${ORDER_FIXTURES}/words
    )
    add_test(
        NAME order_check_${rule}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/order.py check ${rule}
                ${ORDER_FIXTURES}/${rule}
    )
    add_test(
        NAME order_check_${rule}_refuses
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/order.py check ${rule}
                ${ORDER_FIXTURES}/words
    )
    set_tests_properties(order_sort_${rule} order_check_${rule} PROPERTIES LABELS order)
    set_tests_properties(order_check_${rule}_refuses PROPERTIES LABELS order WILL_FAIL TRUE)
endforeach()
add_executable(order_word_check order_word_check.cpp)
target_compile_options(order_word_check PRIVATE -Wall -Werror -Wextra)
add_test(
    NAME order_word_matches_folded
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${ORDER_FIXTURES}/folded_ascii $<TARGET_FILE:order_word_check> ${ORDER_FIXTURES}/words
)
set_tests_properties(order_word_matches_folded PROPERTIES LABELS order)



# mini_build: the whole matchmaker build (build_and_install.py, without these tests) from the fixture data,
# about 4 minutes, of the basespec all into its root, where it has to install into the slot the base's file
# newest didn't name (slot_check.py); mini_library checks the library it installs and compares a dump of it
# with expected/mini_library; mini_build_compiles checks the --time-compiles log it writes; mini_folders
# that the build kept to its root, and what the root, its bases, the base's folder and the newest slot hold,
# and that matchable's install in the build directory holds its tests, which no slot does;
# mini_about what the slot's file about holds; mini_basespec that it keeps its basespec, all, in its build
# directory and beside its library; mini_no_tree that the build read the engine's source the program wrote
# into its build directory, and no source of the repository
set(MINI_BUILD ${CMAKE_CURRENT_BINARY_DIR}/mini_build)
# the pinned toolchain builds every mini build: the one MM_TOOLCHAIN names, else the one of this tree's
# default root, which mini_toolchain_ready builds there first when it isn't there yet. A build reads its
# toolchain from its root, so mini_toolchain_linked, at the end of this file, links it into the root of
# each mini build under the name build_toolchain.py gives it (MINI_ROOTS; toolchain_link.py)
execute_process(
    COMMAND ${Python3_EXECUTABLE} ${BUILD_TOOLCHAIN} -p
    OUTPUT_VARIABLE TOOLCHAIN_OF_TREE OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY
)
get_filename_component(TOOLCHAIN_NAME ${TOOLCHAIN_OF_TREE} NAME)
set(MM_TOOLCHAIN "$ENV{MM_TOOLCHAIN}" CACHE PATH "LLVM install holding the pinned toolchain")
if (MM_TOOLCHAIN)
    set(MINI_TOOLCHAIN_DIR ${MM_TOOLCHAIN})
    add_test(NAME mini_toolchain_ready COMMAND ${CMAKE_COMMAND} -E md5sum ${MM_TOOLCHAIN}/bin/clang++)
else()
    set(MINI_TOOLCHAIN_DIR ${TOOLCHAIN_OF_TREE})
    add_test(NAME mini_toolchain_ready COMMAND ${Python3_EXECUTABLE} ${BUILD_TOOLCHAIN})
endif()
message(STATUS "mini builds use the pinned toolchain in ${MINI_TOOLCHAIN_DIR}")
set_tests_properties(mini_toolchain_ready PROPERTIES
    LABELS mini_build FIXTURES_SETUP mini_toolchain_built TIMEOUT 43200
)
set(MINI_ROOTS ${MINI_BUILD}/root)
# a base lies in its root's folder bases/<base>, which holds its build directory, build, and the slots A
# and B; the file newest there names the slot baked last. IN_NEWEST runs a command with each
# <base's folder>/NEWEST in its arguments naming that slot (newest_slot.py), and SLOT_CHECK runs a bake and
# checks where it installed (slot_check.py). A mini root holds the basespecs it bakes as its own, which
# mini_basespecs, at the end of this file, puts there (root_basespecs.py)
set(MINI_BASE ${MINI_BUILD}/root/bases/all)
set(IN_NEWEST ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/newest_slot.py)
set(SLOT_CHECK ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/slot_check.py)
# a small budget, so the fixture words fill several leaves and routing between them is exercised
set(MINI_LEAF_BUDGET 10)
# so few ints per compiled file of the generated arrays that the fixture's are cut as finely as they can
# be: units of 2 entries, a block of locations per term and a group per chapter
set(MINI_ARRAY_BUDGET 3)
set(MINI_BUILD_COMPILES ${CMAKE_CURRENT_BINARY_DIR}/mini_build_compiles)
add_test(NAME mini_build_compiles_clear COMMAND ${CMAKE_COMMAND} -E rm -f ${MINI_BUILD_COMPILES})
# mini_left_over: the root's data holds two names that begin with a dot before the build, as a fill that
# was stopped leaves them, and mini_root_data finds neither in what the build read
add_test(
    NAME mini_left_over
    COMMAND ${CMAKE_COMMAND} -DDATA=${MINI_BUILD}/root/data -P ${CMAKE_CURRENT_SOURCE_DIR}/left_over.cmake
)
# mini_slots_clear: mini_build bakes a base that has no slot yet, whatever an earlier run of the suite
# left, so it has to install into A
add_test(
    NAME mini_slots_clear
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${MINI_BASE}/newest ${MINI_BASE}/A ${MINI_BASE}/B
)
set_tests_properties(mini_build_compiles_clear mini_left_over mini_slots_clear PROPERTIES
    LABELS mini_build FIXTURES_SETUP mini_build_start
)
add_test(
    NAME mini_build
    COMMAND ${SLOT_CHECK} ${MINI_BASE} ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s
            -j ${MINI_BUILD_JOBS} --bake=all
            --fill=${READER_DATA} --leaf-budget=${MINI_LEAF_BUDGET}
            --array-budget=${MINI_ARRAY_BUDGET}
            --root=${MINI_BUILD}/root ${SHELL_PROGRAM}
            --time-compiles=${MINI_BUILD_COMPILES}
)
# the link pool is sized from the leaf headers
set_tests_properties(mini_build PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED "mini_build_start;mini_toolchain;mini_basespecs"
    FIXTURES_SETUP mini_library
    FAIL_REGULAR_EXPRESSION "the largest needs about 0 MiB"
    TIMEOUT 3600
)
add_test(
    NAME mini_build_compiles
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_build_compiles_check.py
            ${MINI_BUILD_COMPILES} ${MINI_BASE}/build
)
add_test(
    NAME mini_folders
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_folders_check.py
            ${MINI_BUILD} root -- ${MINI_BUILD}/root bases bin build data tests toolchain --
            ${MINI_BUILD}/root/tests CTestTestfile.cmake tools --
            ${MINI_BUILD}/root/bases all -- ${MINI_BASE} build newest A B? --
            ${MINI_BASE}/NEWEST about include lib -- ${MINI_BASE}/NEWEST/include matchable matchmaker --
            ${MINI_BASE}/NEWEST/lib matchable matchmaker --
            ${MINI_BASE}/build/matchable_install include lib share
)
add_test(
    NAME mini_about
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_about_check.py ${MINI_BASE}
            ${REPOSITORY} ${TOOLCHAIN_NAME} debug=0 export=0 leaf_budget=${MINI_LEAF_BUDGET}
)
add_test(
    NAME mini_basespec
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_basespec_check.py
            ${MINI_BASE}/build ${MINI_BASE}/NEWEST/lib/matchmaker ${BASESPECS}/all
)
add_test(
    NAME mini_no_tree
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_no_tree_check.py ${MINI_BASE}/build
            ${REPOSITORY}
)
add_test(
    NAME mini_root_data
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_root_data_check.py ${MINI_BUILD}/root
            ${READER_DATA} ${MINI_BASE}/build
)
set_tests_properties(
    mini_build_compiles mini_folders mini_about mini_basespec mini_no_tree mini_root_data
    PROPERTIES LABELS mini_build FIXTURES_REQUIRED mini_library
)
set_tests_properties(mini_folders mini_about mini_basespec mini_no_tree mini_root_data PROPERTIES
    RESOURCE_LOCK mini_install
)

add_executable(mini_library_check mini_library_check.cpp)
target_compile_options(mini_library_check PRIVATE -Wall -Werror -Wextra)
target_link_libraries(mini_library_check ${CMAKE_DL_LIBS})
add_test(
    NAME mini_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library
            $<TARGET_FILE:mini_library_check> ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_library PROPERTIES LABELS mini_build FIXTURES_REQUIRED mini_library)
add_test(
    NAME mini_library_by_spelling
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library_by_spelling
            $<TARGET_FILE:mini_library_check> --by-spelling
            ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_library_by_spelling PROPERTIES LABELS mini_build FIXTURES_REQUIRED mini_library)
# mini_library_one_check: --check=locations runs the locations check alone; mini_library_unknown_check: a
# name that belongs to no check is refused with the names that do
set(MINI_OTHER_CHECKS
    "terms|longest|ordinal_summation|completion|lookup|lookup_any_case|no_allocations|out_of_range"
)
add_test(
    NAME mini_library_one_check
    COMMAND ${IN_NEWEST} $<TARGET_FILE:mini_library_check> --check=locations
            ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_library_one_check PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_library RESOURCE_LOCK mini_install
    PASS_REGULAR_EXPRESSION "check locations: 0 problems"
    FAIL_REGULAR_EXPRESSION "check (${MINI_OTHER_CHECKS}): "
)
add_test(
    NAME mini_library_unknown_check
    COMMAND mini_library_check --check=spelling ${MINI_BASE}/A/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_library_unknown_check PROPERTIES
    LABELS options
    PASS_REGULAR_EXPRESSION
        "^no check is named spelling\n.*\nchecks: terms longest .* locations out_of_range\n$"
)

# mini_api: the functions the matchmaker.h of mini_build's install declares are the ones its library
# exports, and the ones fixtures/api lists
add_test(
    NAME mini_api
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py ${FIXTURES}/api
            ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_api_check.py
            ${MINI_BASE}/NEWEST/include/matchmaker/matchmaker.h
            ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_api PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_library RESOURCE_LOCK mini_install
)

# mini_array_units: the reader cut the generated arrays of mini_build within the array budget, into the
# units the tests of the cut rely on. mini_array_form: they are in the binary form, the default
set(MINI_ARRAY_UNITS
    as_longest=66 from_longest=66 used_in_book=3 locations=131 chapters=5
    synonyms=131 antonyms=131 embedded=131 ordinal_summations=319
)
add_test(
    NAME mini_array_units
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_array_units_check.py
            ${MINI_BASE}/build ${MINI_ARRAY_BUDGET} ${MINI_ARRAY_UNITS}
)
add_test(
    NAME mini_array_form
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_array_form_check.py
            ${MINI_BASE}/build ${MINI_BASE}/NEWEST/lib/matchmaker binary
)
set_tests_properties(mini_array_units mini_array_form PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_library RESOURCE_LOCK mini_install
)

# mini_leaf_headers: no leaf of mini_build holds a link from a word to other words
add_test(
    NAME mini_leaf_headers
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_leaf_headers_check.py
            ${MINI_BASE}/build
)
set_tests_properties(mini_leaf_headers PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_library RESOURCE_LOCK mini_install
)

# mini_datasets: mini_build wrote each source of the fixture data as a dataset into its workspace,
# the datasets of test/fixtures/importers/expected
add_test(
    NAME mini_datasets
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_datasets_check.py
            ${MINI_BASE}/build ${FIXTURES}/importers/expected
)
set_tests_properties(mini_datasets PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_library RESOURCE_LOCK mini_install
)

# mini_toolchain: the pinned toolchain built everything mini_build installed
add_test(
    NAME mini_toolchain
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/toolchain_check.py
            ${MINI_TOOLCHAIN_DIR} ${MINI_BASE}/NEWEST/lib/matchmaker
)
set_tests_properties(mini_toolchain PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_library RESOURCE_LOCK mini_install
)

# mini_program_toolchain: the pinned toolchain built the program mini_build installed into its root, and
# mini_program_library starts that program on the base mini_build baked, by the base's name
add_test(
    NAME mini_program_toolchain
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/toolchain_check.py ${MINI_TOOLCHAIN_DIR}
            ${MINI_BUILD}/root/bin/matchmaker
)
add_test(
    NAME mini_program_library
    COMMAND ${MINI_BUILD}/root/bin/matchmaker -l all -n -c :len
)
set_tests_properties(mini_program_library PROPERTIES
    PASS_REGULAR_EXPRESSION "letter terms begin at index"
)
set_tests_properties(mini_program_toolchain mini_program_library PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_library RESOURCE_LOCK mini_install
)

# root_compiler_switch: a root's program is built by the compiler of the run at hand; a program built
# with another one is removed with its build directory and built anew (root_compiler_check.py)
add_test(
    NAME root_compiler_switch
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/root_compiler_check.py ${BUILD_AND_INSTALL}
            ${CMAKE_CURRENT_BINARY_DIR}/root_compiler_switch ${MINI_TOOLCHAIN_DIR} ${TOOLCHAIN_NAME}
            -j ${MINI_BUILD_JOBS} ${SHELL_PROGRAM}
)
set_tests_properties(root_compiler_switch PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_toolchain TIMEOUT 3600
)

# root_other_tree: a root's program is built from the source tree of the run at hand; a program that
# another tree built is removed with its build directory and built anew (root_tree_check.py)
add_test(
    NAME root_other_tree
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/root_tree_check.py ${BUILD_AND_INSTALL}
            ${REPOSITORY} ${CMAKE_CURRENT_BINARY_DIR}/root_other_tree -S -j ${MINI_BUILD_JOBS}
            ${SHELL_PROGRAM}
)
set_tests_properties(root_other_tree PROPERTIES LABELS mini_build TIMEOUT 3600)

# root_moved: a root that is moved goes on where it now lies: its program starts on its base, runs the
# root's tests and bakes from nothing there, and the script builds the program again
# (root_moved_check.py). The root gets its basespec by a fill, so this is also the one bake of a basespec
# that a fill brought

add_test(
    NAME root_moved
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/root_moved_check.py ${BUILD_AND_INSTALL}
            ${CMAKE_CURRENT_BINARY_DIR}/root_moved ${MINI_TOOLCHAIN_DIR} ${TOOLCHAIN_NAME} ${BASESPECS}/all
            ${READER_DATA} ${MINI_BUILD_JOBS} -s ${SHELL_PROGRAM} --
            --leaf-budget=${MINI_LEAF_BUDGET} --array-budget=${MINI_ARRAY_BUDGET}
)
set_tests_properties(root_moved PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_toolchain TIMEOUT 3600
)

# mini_levels: mini_build compiled its leaves at -O1 and the rest of its libraries at -O3
add_test(
    NAME mini_levels
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_levels_check.py ${MINI_BASE}/build
            -O1 -O3
)
set_tests_properties(mini_levels PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_library RESOURCE_LOCK mini_install SKIP_RETURN_CODE 77
)

# mini_close: the library mini_build installs, opened and closed four times, unloads with its leaf
# libraries at each close and gives back what it allocated (counted through glibc's malloc), and its first
# call after each open, mm_count(), allocates nothing
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(mini_close_check mini_close_check.cpp)
    target_compile_options(mini_close_check PRIVATE -Wall -Werror -Wextra)
    target_link_libraries(mini_close_check ${CMAKE_DL_LIBS})
    add_test(
        NAME mini_close
        COMMAND ${IN_NEWEST} $<TARGET_FILE:mini_close_check>
                ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
    )
    set_tests_properties(mini_close PROPERTIES
        LABELS mini_build FIXTURES_REQUIRED mini_library RESOURCE_LOCK mini_install
    )
endif()

# mini_rerun: the data reader again (-r -f) on mini_build's build with the same data, which compiles
# nothing in the workspace, then mini_rerun_library checks what it installs; it rewrites the install that
# mini_library reads, so those tests take turns with it
set(MINI_RERUN_COMPILES ${CMAKE_CURRENT_BINARY_DIR}/mini_rerun_compiles)
add_test(NAME mini_rerun_compiles_clear COMMAND ${CMAKE_COMMAND} -E rm -f ${MINI_RERUN_COMPILES})
set_tests_properties(mini_rerun_compiles_clear PROPERTIES LABELS mini_build FIXTURES_SETUP mini_rerun_start)
add_test(
    NAME mini_rerun
    COMMAND ${SLOT_CHECK} ${MINI_BASE} ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s --bake=all -r -f
            -j ${MINI_BUILD_JOBS} --fill=${READER_DATA}
            --leaf-budget=${MINI_LEAF_BUDGET} --array-budget=${MINI_ARRAY_BUDGET}
            --root=${MINI_BUILD}/root ${SHELL_PROGRAM}
            --time-compiles=${MINI_RERUN_COMPILES}
)
set_tests_properties(mini_rerun PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED "mini_library;mini_rerun_start"
    FIXTURES_SETUP mini_rerun
    TIMEOUT 3600
)
add_test(
    NAME mini_rerun_compiles
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_rerun_check.py
            ${MINI_RERUN_COMPILES} ${MINI_BASE}/build
)
set_tests_properties(mini_rerun_compiles PROPERTIES LABELS mini_build FIXTURES_REQUIRED mini_rerun)
add_test(
    NAME mini_rerun_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library
            $<TARGET_FILE:mini_library_check> ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_rerun_library PROPERTIES LABELS mini_build FIXTURES_REQUIRED mini_rerun)
set_tests_properties(mini_library mini_library_by_spelling mini_rerun mini_rerun_library
    PROPERTIES RESOURCE_LOCK mini_install)

# mini_stopped: -r on mini_build's build compiles nothing. A run that writes the workspace anew (-r -f) is
# stopped while the data reader runs, twice: -r -f after it compiles no source of the library, and -r
# alone compiles nothing and goes on from the workspace as it was. Then -r writes an edited leaf table
# again and compiles it alone, and -f compiles the one source of the data reader whose object is gone and
# nothing else. mini_stopped_library: the library is as it was after that.
# mini_stopped_fresh: a build that starts fresh, in a build directory of its own, is stopped the same
# way, and -r runs the data reader again
set(MINI_STOPPED_CHECK ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_stopped_check.py
    ${BUILD_AND_INSTALL}
)
set(MINI_STOPPED_OPTIONS
    -s -j ${MINI_BUILD_JOBS} --bake=all --fill=${READER_DATA}
    --leaf-budget=${MINI_LEAF_BUDGET} --array-budget=${MINI_ARRAY_BUDGET}
)
add_test(
    NAME mini_stopped
    COMMAND ${MINI_STOPPED_CHECK} ${MINI_BASE} ${CMAKE_CURRENT_BINARY_DIR}/mini_stopped rerun
            ${MINI_STOPPED_OPTIONS}
            --root=${MINI_BUILD}/root ${SHELL_PROGRAM}
)
set_tests_properties(mini_stopped PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED mini_library
    FIXTURES_SETUP mini_stopped
    DEPENDS "mini_rerun;mini_rerun_library"
    RESOURCE_LOCK mini_install
    TIMEOUT 3600
)
add_test(
    NAME mini_stopped_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library
            $<TARGET_FILE:mini_library_check> ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_stopped_library PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_stopped RESOURCE_LOCK mini_install
)
set(MINI_STOPPED_FRESH ${CMAKE_CURRENT_BINARY_DIR}/mini_stopped_fresh)
set(MINI_STOPPED_FRESH_BASE ${MINI_STOPPED_FRESH}/root/bases/all)
list(APPEND MINI_ROOTS ${MINI_STOPPED_FRESH}/root)
add_test(
    NAME mini_stopped_fresh
    COMMAND ${MINI_STOPPED_CHECK} ${MINI_STOPPED_FRESH_BASE} ${MINI_STOPPED_FRESH}/logs fresh
            ${MINI_STOPPED_OPTIONS}
            --root=${MINI_STOPPED_FRESH}/root ${SHELL_PROGRAM}
)
set_tests_properties(mini_stopped_fresh PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED "mini_toolchain;mini_basespecs" TIMEOUT 3600
)

# mini_moved: the data reader again (-r -f) on the same build, with the text of two posts trading places.
# No leaf holds a location, so mini_moved_compiles finds only the units of the arrays that hold the two
# posts and their terms' locations compiled again (no term's links among them), and mini_moved_library
# finds the text where it now is.
# mini_moved_back runs the reader on the fixture data again (timing compiles too, which keeps the build's
# compile commands) and mini_moved_back_library checks that the first library is back; the tests that read
# the install run before all of these
set(MINI_MOVED_DATA ${CMAKE_CURRENT_BINARY_DIR}/mini_moved_data)
set(MINI_MOVED_COMPILES ${CMAKE_CURRENT_BINARY_DIR}/mini_moved_compiles)
add_test(
    NAME mini_moved_data
    COMMAND ${CMAKE_COMMAND} -DDATA=${READER_DATA} -DOUT=${MINI_MOVED_DATA}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/moved_text_data.cmake
)
add_test(NAME mini_moved_compiles_clear COMMAND ${CMAKE_COMMAND} -E rm -f ${MINI_MOVED_COMPILES})
set_tests_properties(mini_moved_data mini_moved_compiles_clear PROPERTIES
    LABELS mini_build FIXTURES_SETUP mini_moved_start
)
add_test(
    NAME mini_moved
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s --bake=all -r -f
            -j ${MINI_BUILD_JOBS} --fill=${MINI_MOVED_DATA}
            --leaf-budget=${MINI_LEAF_BUDGET} --array-budget=${MINI_ARRAY_BUDGET}
            --root=${MINI_BUILD}/root ${SHELL_PROGRAM}
            --time-compiles=${MINI_MOVED_COMPILES}
)
set_tests_properties(mini_moved PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED "mini_library;mini_moved_start"
    FIXTURES_SETUP mini_moved
    DEPENDS "mini_library;mini_library_by_spelling;mini_array_units;mini_rerun;mini_rerun_library"
    TIMEOUT 3600
)
set_property(TEST mini_moved APPEND PROPERTY DEPENDS mini_stopped mini_stopped_library)
add_test(
    NAME mini_moved_compiles
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_rerun_check.py
            ${MINI_MOVED_COMPILES} ${MINI_BASE}/build moved_text
)
add_test(
    NAME mini_moved_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library_moved_text
            $<TARGET_FILE:mini_library_check> ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_moved_compiles mini_moved_library PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_moved
)
add_test(
    NAME mini_moved_back
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s --bake=all -r -f
            -j ${MINI_BUILD_JOBS} --fill=${READER_DATA}
            --leaf-budget=${MINI_LEAF_BUDGET} --array-budget=${MINI_ARRAY_BUDGET}
            --root=${MINI_BUILD}/root ${SHELL_PROGRAM}
            --time-compiles=${MINI_MOVED_COMPILES}
)
set_tests_properties(mini_moved_back PROPERTIES
    LABELS mini_build FIXTURES_CLEANUP mini_moved FIXTURES_SETUP mini_moved_back TIMEOUT 3600
)
add_test(
    NAME mini_moved_back_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library
            $<TARGET_FILE:mini_library_check> ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_moved_back_library PROPERTIES LABELS mini_build FIXTURES_REQUIRED mini_moved_back)
set_tests_properties(mini_moved mini_moved_library mini_moved_back mini_moved_back_library
    PROPERTIES RESOURCE_LOCK mini_install)

# mini_added: the same build from the fixture data with one more dictionary word, aardvark, which moves
# every term after it one alphabetic index up. No leaf holds an index, so mini_added_leaves finds the
# header mini_build has for every leaf but the one that holds the word, and mini_added_library finds every
# link on the terms where they now are. It times its compiles as mini_removed does, so the two compile
# with the same commands
set(MINI_ADDED ${CMAKE_CURRENT_BINARY_DIR}/mini_added)
set(MINI_ADDED_BASE ${MINI_ADDED}/root/bases/all)
list(APPEND MINI_ROOTS ${MINI_ADDED}/root)
set(MINI_ADDED_DATA ${CMAKE_CURRENT_BINARY_DIR}/mini_added_data)
set(MINI_ADDED_COMPILES ${CMAKE_CURRENT_BINARY_DIR}/mini_added_compiles)
add_test(
    NAME mini_added_data
    COMMAND ${CMAKE_COMMAND} -DDATA=${READER_DATA} -DOUT=${MINI_ADDED_DATA} -DWORD=aardvark
            -P ${CMAKE_CURRENT_SOURCE_DIR}/added_word_data.cmake
)
add_test(NAME mini_added_compiles_clear COMMAND ${CMAKE_COMMAND} -E rm -f ${MINI_ADDED_COMPILES})
set_tests_properties(mini_added_data mini_added_compiles_clear PROPERTIES
    LABELS mini_build FIXTURES_SETUP mini_added_start
)
add_test(
    NAME mini_added
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s
            -j ${MINI_BUILD_JOBS} --fill=${MINI_ADDED_DATA}
            --leaf-budget=${MINI_LEAF_BUDGET} --array-budget=${MINI_ARRAY_BUDGET}
            --bake=all
            --root=${MINI_ADDED}/root ${SHELL_PROGRAM}
            --time-compiles=${MINI_ADDED_COMPILES}
)
set_tests_properties(mini_added PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED "mini_toolchain;mini_basespecs;mini_added_start"
    FIXTURES_SETUP mini_added
    TIMEOUT 3600
)
add_test(
    NAME mini_added_leaves
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_added_check.py
            ${MINI_BASE}/build ${MINI_ADDED_BASE}/build aardvark
)
set_tests_properties(mini_added_leaves PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED "mini_library;mini_added" RESOURCE_LOCK mini_install
)
add_test(
    NAME mini_added_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library_added_word
            $<TARGET_FILE:mini_library_check> ${MINI_ADDED_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_added_library PROPERTIES LABELS mini_build FIXTURES_REQUIRED mini_added)

# mini_removed: the data reader again (-f) on mini_added's build with the fixture data, which takes
# aardvark out again, after the tests of mini_added. mini_removed_compiles checks that the leaf that held
# the word was compiled again and a block of the ordinal summations, and none of matchmaker's own sources
# but the tables; mini_removed_library that the library is mini_build's again
set(MINI_REMOVED_COMPILES ${CMAKE_CURRENT_BINARY_DIR}/mini_removed_compiles)
add_test(NAME mini_removed_compiles_clear COMMAND ${CMAKE_COMMAND} -E rm -f ${MINI_REMOVED_COMPILES})
set_tests_properties(mini_removed_compiles_clear PROPERTIES
    LABELS mini_build FIXTURES_SETUP mini_removed_start
)
add_test(
    NAME mini_removed
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s --bake=all -f
            -j ${MINI_BUILD_JOBS} --fill=${READER_DATA}
            --leaf-budget=${MINI_LEAF_BUDGET} --array-budget=${MINI_ARRAY_BUDGET}
            --root=${MINI_ADDED}/root ${SHELL_PROGRAM}
            --time-compiles=${MINI_REMOVED_COMPILES}
)
set_tests_properties(mini_removed PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED "mini_added;mini_removed_start"
    FIXTURES_SETUP mini_removed
    DEPENDS "mini_added_leaves;mini_added_library"
    TIMEOUT 3600
)
add_test(
    NAME mini_removed_compiles
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_rerun_check.py
            ${MINI_REMOVED_COMPILES} ${MINI_ADDED_BASE}/build removed_word
)
add_test(
    NAME mini_removed_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library
            $<TARGET_FILE:mini_library_check> ${MINI_ADDED_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_removed_compiles mini_removed_library PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_removed
)

# mini_recut: the data reader again (-f alone, which goes on with a build) on the same build and data with
# a larger array budget, which
# puts the chapters two to a group, every term's locations and links in one block each and each other
# array in one unit. mini_recut_units checks the cut, mini_recut_compiles that the units and the tables
# were compiled again and no leaf, and mini_recut_library that the library answers as before. It runs
# after every test of the first cut and leaves the build cut this way
set(MINI_RECUT_BUDGET 350)
set(MINI_RECUT_COMPILES ${CMAKE_CURRENT_BINARY_DIR}/mini_recut_compiles)
add_test(NAME mini_recut_compiles_clear COMMAND ${CMAKE_COMMAND} -E rm -f ${MINI_RECUT_COMPILES})
set_tests_properties(mini_recut_compiles_clear PROPERTIES LABELS mini_build FIXTURES_SETUP mini_recut_start)
add_test(
    NAME mini_recut
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s --bake=all -f
            -j ${MINI_BUILD_JOBS} --fill=${READER_DATA}
            --leaf-budget=${MINI_LEAF_BUDGET} --array-budget=${MINI_RECUT_BUDGET}
            --root=${MINI_BUILD}/root ${SHELL_PROGRAM}
            --time-compiles=${MINI_RECUT_COMPILES}
)
set_tests_properties(mini_recut PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED "mini_library;mini_recut_start"
    FIXTURES_SETUP mini_recut
    TIMEOUT 3600
)
set_property(TEST mini_recut APPEND PROPERTY DEPENDS
    mini_library mini_library_by_spelling mini_library_one_check mini_array_units mini_leaf_headers
    mini_toolchain mini_rerun mini_rerun_compiles mini_rerun_library
    mini_moved mini_moved_compiles mini_moved_library mini_moved_back mini_moved_back_library
    mini_added_leaves
)
add_test(
    NAME mini_recut_units
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_array_units_check.py
            ${MINI_BASE}/build ${MINI_RECUT_BUDGET}
            as_longest=1 from_longest=1 used_in_book=1 locations=1 chapters=3
            synonyms=1 antonyms=1 embedded=1 ordinal_summations=3
)
add_test(
    NAME mini_recut_compiles
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_rerun_check.py
            ${MINI_RECUT_COMPILES} ${MINI_BASE}/build recut
)
add_test(
    NAME mini_recut_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library
            $<TARGET_FILE:mini_library_check> ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_recut_units mini_recut_compiles mini_recut_library PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_recut
)
set_tests_properties(mini_recut mini_recut_units mini_recut_library PROPERTIES RESOURCE_LOCK mini_install)

# mini_text: the data reader again (-f) on the same build and data with --array-form=text and the
# first budget, after every test of the binary form. mini_text_form checks that the arrays are text and
# the install records it, mini_text_units that the cut is the one mini_array_units found,
# mini_text_compiles that every array source and the tables were compiled again and no leaf,
# mini_text_library that the library answers as before, and mini_text_basespec that the build still keeps
# its basespec after every run that went on with it. It leaves the build in the text form
set(MINI_TEXT_COMPILES ${CMAKE_CURRENT_BINARY_DIR}/mini_text_compiles)
add_test(NAME mini_text_compiles_clear COMMAND ${CMAKE_COMMAND} -E rm -f ${MINI_TEXT_COMPILES})
set_tests_properties(mini_text_compiles_clear PROPERTIES LABELS mini_build FIXTURES_SETUP mini_text_start)
add_test(
    NAME mini_text
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s --bake=all -f
            -j ${MINI_BUILD_JOBS} --fill=${READER_DATA}
            --leaf-budget=${MINI_LEAF_BUDGET} --array-budget=${MINI_ARRAY_BUDGET} --array-form=text
            --root=${MINI_BUILD}/root ${SHELL_PROGRAM}
            --time-compiles=${MINI_TEXT_COMPILES}
)
set_tests_properties(mini_text PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED "mini_library;mini_text_start"
    FIXTURES_SETUP mini_text
    TIMEOUT 3600
)
set_property(TEST mini_text APPEND PROPERTY DEPENDS
    mini_array_form mini_recut mini_recut_units mini_recut_compiles mini_recut_library
)
add_test(
    NAME mini_text_form
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_array_form_check.py
            ${MINI_BASE}/build ${MINI_BASE}/NEWEST/lib/matchmaker text
)
add_test(
    NAME mini_text_units
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_array_units_check.py
            ${MINI_BASE}/build ${MINI_ARRAY_BUDGET} ${MINI_ARRAY_UNITS}
)
add_test(
    NAME mini_text_compiles
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_rerun_check.py
            ${MINI_TEXT_COMPILES} ${MINI_BASE}/build form
)
add_test(
    NAME mini_text_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library
            $<TARGET_FILE:mini_library_check> ${MINI_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
add_test(
    NAME mini_text_basespec
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_basespec_check.py
            ${MINI_BASE}/build ${MINI_BASE}/NEWEST/lib/matchmaker ${BASESPECS}/all
)
set_tests_properties(mini_text_form mini_text_units mini_text_compiles mini_text_library mini_text_basespec
    PROPERTIES LABELS mini_build FIXTURES_REQUIRED mini_text
)
set_tests_properties(mini_text mini_text_form mini_text_units mini_text_library mini_text_basespec PROPERTIES
    RESOURCE_LOCK mini_install
)

# mini_q: the same build of the base q, which installs under the names every build has; mini_q_library
# checks the library it installs and compares a dump of it with expected/mini_library_q, mini_q_datasets
# finds the datasets mini_datasets finds, and mini_q_basespec the basespec q in the build directory and beside
# the library. mini_q_folders finds the root alone, the one base in it and what its folder holds.
# mini_q_data packs the fixture data the way matchmaker/data_reader/data is
# packed (packed_data.cmake), and the build reads that: the library and the datasets are those of the
# fixture data as it lies unpacked
set(MINI_Q ${CMAKE_CURRENT_BINARY_DIR}/mini_q)
set(MINI_Q_BASE ${MINI_Q}/root/bases/q)
list(APPEND MINI_ROOTS ${MINI_Q}/root)
set(MINI_Q_DATA ${CMAKE_CURRENT_BINARY_DIR}/mini_q_data)
add_test(
    NAME mini_q_data
    COMMAND ${CMAKE_COMMAND} -DDATA=${READER_DATA} -DOUT=${MINI_Q_DATA}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/packed_data.cmake
)
set_tests_properties(mini_q_data PROPERTIES
    LABELS mini_build FIXTURES_SETUP mini_q_start
)
add_test(
    NAME mini_q
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s --bake=q
            -j ${MINI_BUILD_JOBS} --fill=${MINI_Q_DATA}
            --leaf-budget=${MINI_LEAF_BUDGET}
            --root=${MINI_Q}/root ${SHELL_PROGRAM}
)
set_tests_properties(mini_q PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED "mini_toolchain;mini_basespecs;mini_q_start"
    FIXTURES_SETUP mini_q
    TIMEOUT 3600
)
add_test(
    NAME mini_q_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library_q
            $<TARGET_FILE:mini_library_check> ${MINI_Q_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
add_test(
    NAME mini_q_datasets
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_datasets_check.py
            ${MINI_Q_BASE}/build ${FIXTURES}/importers/expected
)
add_test(
    NAME mini_q_folders
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_folders_check.py ${MINI_Q}
            root -- ${MINI_Q}/root/bases q -- ${MINI_Q_BASE} build newest A B?
)
add_test(
    NAME mini_q_basespec
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_basespec_check.py
            ${MINI_Q_BASE}/build ${MINI_Q_BASE}/NEWEST/lib/matchmaker ${BASESPECS}/q
)
set_tests_properties(mini_q_library mini_q_datasets mini_q_folders mini_q_basespec PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_q
)

# mini_no_book: the same build from a basespec that names the datasets of all and no book;
# mini_no_book_library checks the library it installs, which has every word of the dictionaries and no
# book, and compares a dump of it with expected/mini_library_no_book
set(MINI_NO_BOOK ${CMAKE_CURRENT_BINARY_DIR}/mini_no_book)
set(MINI_NO_BOOK_BASE ${MINI_NO_BOOK}/root/bases/no_book)
list(APPEND MINI_ROOTS ${MINI_NO_BOOK}/root)
add_test(
    NAME mini_no_book
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s
            --bake=no_book
            -j ${MINI_BUILD_JOBS} --fill=${READER_DATA}
            --leaf-budget=${MINI_LEAF_BUDGET}
            --root=${MINI_NO_BOOK}/root ${SHELL_PROGRAM}
)
set_tests_properties(mini_no_book PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED "mini_toolchain;mini_basespecs"
    FIXTURES_SETUP mini_no_book
    TIMEOUT 3600
)
add_test(
    NAME mini_no_book_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library_no_book
            $<TARGET_FILE:mini_library_check> ${MINI_NO_BOOK_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
set_tests_properties(mini_no_book_library PROPERTIES LABELS mini_build FIXTURES_REQUIRED mini_no_book)

# mini_system: the same build with -S, the system compiler in place of the toolchain; mini_system_library
# checks that its library matches mini_library, mini_system_compiler that the toolchain check tells the
# two apart, mini_system_program_compiler the same of the program in its root, mini_system_form that
# its arrays are in the binary form, and mini_system_levels that it
# compiled its leaves at -O1 and the rest of its libraries at -O3. mini_system_text runs the data
# reader again (-f) with --array-form=text after those, and mini_system_text_form and
# mini_system_text_library check its arrays and its library
set(MINI_SYSTEM ${CMAKE_CURRENT_BINARY_DIR}/mini_system)
set(MINI_SYSTEM_BASE ${MINI_SYSTEM}/root/bases/all)
add_test(
    NAME mini_system
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s -S
            --bake=all
            -j ${MINI_BUILD_JOBS} --fill=${READER_DATA} --leaf-budget=${MINI_LEAF_BUDGET}
            --root=${MINI_SYSTEM}/root ${SHELL_PROGRAM}
)
set_tests_properties(mini_system PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_basespecs FIXTURES_SETUP mini_system TIMEOUT 3600
)
add_test(
    NAME mini_system_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library
            $<TARGET_FILE:mini_library_check> ${MINI_SYSTEM_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
add_test(
    NAME mini_system_compiler
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/toolchain_check.py
            ${MINI_TOOLCHAIN_DIR} ${MINI_SYSTEM_BASE}/NEWEST/lib/matchmaker
)
add_test(
    NAME mini_system_program_compiler
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/toolchain_check.py ${MINI_TOOLCHAIN_DIR}
            ${MINI_SYSTEM}/root/bin/matchmaker
)
add_test(
    NAME mini_system_form
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_array_form_check.py
            ${MINI_SYSTEM_BASE}/build ${MINI_SYSTEM_BASE}/NEWEST/lib/matchmaker binary
)
add_test(
    NAME mini_system_levels
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_levels_check.py ${MINI_SYSTEM_BASE}/build
            -O1 -O3
)
add_test(
    NAME mini_system_about
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_about_check.py ${MINI_SYSTEM_BASE}
            ${REPOSITORY} system debug=0 export=0 leaf_budget=${MINI_LEAF_BUDGET} array_budget=1000000
            array_form=binary
)
# mini_system_goes_on: a bake that goes on with -r reads no data, so the budgets it names change
# nothing, and mini_system_goes_on_about finds the budgets the data was read with in the slot it wrote
add_test(
    NAME mini_system_goes_on
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s -S --bake=all -r -j ${MINI_BUILD_JOBS}
            --fill=${READER_DATA} --leaf-budget=99 --array-budget=4096
            --root=${MINI_SYSTEM}/root ${SHELL_PROGRAM}
)
set_tests_properties(mini_system_goes_on PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_system FIXTURES_SETUP mini_system_went_on TIMEOUT 3600
    DEPENDS "mini_system_library;mini_system_compiler;mini_system_form;mini_system_levels;mini_system_about"
)
add_test(
    NAME mini_system_goes_on_about
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_about_check.py ${MINI_SYSTEM_BASE}
            ${REPOSITORY} system debug=0 export=0 leaf_budget=${MINI_LEAF_BUDGET} array_budget=1000000
            array_form=binary
)
set_tests_properties(mini_system_goes_on_about PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED "mini_system;mini_system_went_on"
)
set_tests_properties(mini_system_library mini_system_form mini_system_levels mini_system_about PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_system
)
set_tests_properties(mini_system_levels PROPERTIES SKIP_RETURN_CODE 77)
set_tests_properties(mini_system_compiler mini_system_program_compiler PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED "mini_system;mini_toolchain" WILL_FAIL TRUE
)
add_test(
    NAME mini_system_text
    COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s --bake=all -f -S
            -j ${MINI_BUILD_JOBS} --fill=${READER_DATA} --leaf-budget=${MINI_LEAF_BUDGET}
            --array-form=text
            --root=${MINI_SYSTEM}/root ${SHELL_PROGRAM}
)
set_tests_properties(mini_system_text PROPERTIES
    LABELS mini_build
    FIXTURES_REQUIRED mini_system
    FIXTURES_SETUP mini_system_text
    DEPENDS "mini_system_library;mini_system_compiler;mini_system_form;mini_system_levels;mini_system_about;mini_system_goes_on_about"
    TIMEOUT 3600
)
add_test(
    NAME mini_system_text_form
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_array_form_check.py
            ${MINI_SYSTEM_BASE}/build ${MINI_SYSTEM_BASE}/NEWEST/lib/matchmaker text
)
add_test(
    NAME mini_system_text_library
    COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/expect_output.py
            ${READER_EXPECTED}/mini_library
            $<TARGET_FILE:mini_library_check> ${MINI_SYSTEM_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
)
add_test(
    NAME mini_system_text_about
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_about_check.py ${MINI_SYSTEM_BASE}
            ${REPOSITORY} system debug=0 export=0 leaf_budget=${MINI_LEAF_BUDGET} array_budget=1000000
            array_form=text
)
set_tests_properties(mini_system_text_form mini_system_text_library mini_system_text_about PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_system_text
)
set_tests_properties(mini_system_library mini_system_compiler mini_system_program_compiler
    mini_system_form mini_system_levels mini_system_about mini_system_goes_on mini_system_goes_on_about
    mini_system_text mini_system_text_form
    mini_system_text_library mini_system_text_about
    PROPERTIES RESOURCE_LOCK mini_system_install
)
# mini_system_close: mini_close on mini_system's library, before mini_system_text builds it again
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_test(
        NAME mini_system_close
        COMMAND ${IN_NEWEST} $<TARGET_FILE:mini_close_check>
                ${MINI_SYSTEM_BASE}/NEWEST/lib/matchmaker/libmatchmaker.so
    )
    set_tests_properties(mini_system_close PROPERTIES
        LABELS mini_build FIXTURES_REQUIRED mini_system RESOURCE_LOCK mini_system_install
    )
    set_property(TEST mini_system_text APPEND PROPERTY DEPENDS mini_system_close)
endif()

# mini_export: the same build with -e, which exports every symbol and installs a type header per leaf;
# mini_export_about finds that setting in the slot's file about;
# mini_export_units builds two units of words against that install with the toolchain that built it, and
# loads, unloads and swaps them
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(MINI_EXPORT ${CMAKE_CURRENT_BINARY_DIR}/mini_export)
set(MINI_EXPORT_BASE ${MINI_EXPORT}/root/bases/all)
    list(APPEND MINI_ROOTS ${MINI_EXPORT}/root)
    add_test(
        NAME mini_export
        COMMAND ${Python3_EXECUTABLE} ${BUILD_AND_INSTALL} -s -e
                --bake=all
                -j ${MINI_BUILD_JOBS} --fill=${READER_DATA}
                --leaf-budget=${MINI_LEAF_BUDGET}
                --root=${MINI_EXPORT}/root ${SHELL_PROGRAM}
    )
    set_tests_properties(mini_export PROPERTIES
        LABELS mini_build
        FIXTURES_REQUIRED "mini_toolchain;mini_basespecs"
        FIXTURES_SETUP mini_export
        TIMEOUT 3600
    )
    add_test(
        NAME mini_export_units
        COMMAND ${IN_NEWEST} ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_export_check.py
                ${MINI_TOOLCHAIN_DIR} ${MINI_EXPORT_BASE}/NEWEST ${MINI_EXPORT}/units
    )
    add_test(
        NAME mini_export_about
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/mini_about_check.py ${MINI_EXPORT_BASE}
                ${REPOSITORY} ${TOOLCHAIN_NAME} debug=0 export=1 leaf_budget=${MINI_LEAF_BUDGET}
                array_budget=1000000 array_form=binary
    )
    set_tests_properties(mini_export_units mini_export_about PROPERTIES
        LABELS mini_build FIXTURES_REQUIRED mini_export
    )
endif()

# mini_basespecs: each mini root holds the basespecs that come with matchmaker and the fixture's as its own,
# before its first bake
add_test(
    NAME mini_basespecs
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/root_basespecs.py ${BASESPECS} ${READER_BASESPECS} --
            ${MINI_ROOTS} ${MINI_SYSTEM}/root
)
set_tests_properties(mini_basespecs PROPERTIES LABELS mini_build FIXTURES_SETUP mini_basespecs)
add_test(
    NAME mini_toolchain_linked
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/toolchain_link.py ${MINI_TOOLCHAIN_DIR}
            ${TOOLCHAIN_NAME} ${MINI_ROOTS}
)
set_tests_properties(mini_toolchain_linked PROPERTIES
    LABELS mini_build FIXTURES_REQUIRED mini_toolchain_built FIXTURES_SETUP mini_toolchain
)
