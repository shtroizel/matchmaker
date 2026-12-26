#pragma once

#include <filesystem>
#include <span>
#include <string>



/*
    The engine's source as the program carries it: what a bake reads of matchable and of the library, its
    reader and its importers, taken into the program as bytes when the program is built
    (engine_source.cmake). matchable's tests are among it. Data and the library's tests are left out.
*/

namespace driver
{
    struct CarriedFile
    {
        // the file's path from the repository's top, its parts joined by /
        char const * name;
        char const * begin;
        char const * end;
    };

    std::span<CarriedFile const> engine_source();

    // makes folder hold the engine's source and nothing else: writes each file whose bytes the folder
    // doesn't hold, read-only, leaves the others untouched, and removes what the program doesn't carry.
    // Gives what went wrong, or nothing
    std::string write_engine_source(std::filesystem::path const & folder);
}
