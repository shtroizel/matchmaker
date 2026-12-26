# The engine's source, which the driver carries into the program: what a bake reads of matchable and of
# the library, its reader and its importers, each file by its path from the repository's top, with the
# license of each beside it. matchable's tests are among it, which a bake builds and runs. Data, the
# library's tests and the program's own source are left out. A file that joins one of these folders is
# carried from the next build on, and a changed file is taken in again by the build that follows. Sets
# engine_source_carried, the source file the driver's library is built with

get_filename_component(engine_top ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)

file(GLOB engine_files CONFIGURE_DEPENDS RELATIVE ${engine_top}
    ${engine_top}/LICENSE
    ${engine_top}/matchable/LICENSE
    ${engine_top}/matchable/CMakeLists.txt
    ${engine_top}/matchable/config.cmake.in
    ${engine_top}/matchable/scripts/build_and_install.py
    ${engine_top}/matchable/test_scripts/*.sh
    ${engine_top}/matchmaker/data_reader/CMakeLists.txt
    ${engine_top}/matchmaker/data_reader/scripts/*.py
    ${engine_top}/matchmaker/scripts/*.py
    ${engine_top}/matchmaker/workspace_common/CMakeLists.txt
    ${engine_top}/matchmaker/workspace_common/*.cmake
    ${engine_top}/matchmaker/workspace_common/*.in
    ${engine_top}/matchmaker/workspace_common/*.map
)

set(engine_code_patterns "")
foreach(folder
        matchable/include
        matchable/src
        matchable/test
        matchmaker/include
        matchmaker/src
        matchmaker/templates
        matchmaker/data_reader/common
        matchmaker/data_reader/importers
        matchmaker/data_reader/include
        matchmaker/data_reader/src)
    foreach(kind h cpp inc)
        list(APPEND engine_code_patterns ${engine_top}/${folder}/*.${kind})
    endforeach()
endforeach()
file(GLOB_RECURSE engine_code CONFIGURE_DEPENDS RELATIVE ${engine_top} ${engine_code_patterns})

# an editor's lock or swap file begins with a dot
list(APPEND engine_files ${engine_code})
list(FILTER engine_files EXCLUDE REGEX "(^|/)\\.")
list(SORT engine_files)

set(engine_takes "")
set(engine_table "")
set(engine_paths "")
set(engine_count 0)
foreach(name ${engine_files})
    string(APPEND engine_takes "DRIVER_CARRY(${engine_count}, \"${engine_top}/${name}\")\n")
    string(APPEND engine_table "        {\"${name}\", DRIVER_CARRIED(${engine_count})},\n")
    list(APPEND engine_paths ${engine_top}/${name})
    math(EXPR engine_count "${engine_count} + 1")
endforeach()

set(engine_source_carried ${CMAKE_CURRENT_BINARY_DIR}/engine_source_carried.cpp)
file(GENERATE OUTPUT ${engine_source_carried} CONTENT
"// written by driver/engine_source.cmake
#include \"carry.h\"

${engine_takes}
namespace driver
{
    extern CarriedFile const carried[] = {
${engine_table}    };
    extern std::size_t const carried_count = ${engine_count};
}
")
set_source_files_properties(
    ${engine_source_carried} PROPERTIES GENERATED TRUE OBJECT_DEPENDS "${engine_paths}"
)
