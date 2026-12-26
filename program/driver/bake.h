#pragma once

#include <filesystem>
#include <string>



/*
    A bake builds a library, a base, from a basespec of the root the program lies in: the file of the
    base's name in <root>/data/basespecs. The base's folder is <root>/bases/<base>, with its build
    directory, build,
    and the slots a bake installs into (slots.h). A bake writes the engine's source the program carries
    into the build directory and builds from there, so it reads no tree of source: the tests it is given,
    matchable with its tests, which it runs, the data reader and the importers, which it runs on the
    root's data, and then the workspace they fill. It installs into the slot that doesn't hold the base as
    it was baked last, writes the slot's file about (about.h) and names the slot in the base's file newest.
*/

namespace driver
{
    struct Bake
    {
        // the name of the base to bake, which is its basespec's
        std::string base;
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
        // goes on with the base's build directory, and the basespec it keeps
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
