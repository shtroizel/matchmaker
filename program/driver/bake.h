#pragma once

#include <filesystem>
#include <string>



/*
    A bake builds a library. It writes the engine's source the program carries into its build directory and
    builds from there, so it reads no tree of source: the tests it is given, matchable, the data reader and
    the importers, which it runs on the data, and then the workspace they fill.
*/

namespace driver
{
    struct Bake
    {
        // the file that lists what the library is built from, for a bake from nothing
        std::filesystem::path base;
        std::filesystem::path build_dir;
        std::filesystem::path install_dir;
        // the folder that holds the data, as its origin has it
        std::filesystem::path data_dir;
        // the tests to build and run before a bake from nothing, when there are any
        std::filesystem::path tests;
        // the file each compile's time and memory are written to, when they are timed
        std::filesystem::path time_compiles;
        std::string linker;
        // empty: the processor count
        std::string jobs;
        std::string leaf_budget{"170"};
        std::string array_budget{"1000000"};
        std::string array_form{"binary"};
        // goes on with the build directory
        bool incremental{false};
        // reads the data again
        bool fresh_data{false};
        bool debug{false};
        bool export_all{false};
        // the system's compiler in place of the toolchain that built the program
        bool system_compiler{false};
    };

    // bakes, saying what it does on stdout, and gives the exit status
    int bake(Bake const & bake);
}
