#pragma once

#include <iosfwd>
#include <string>

#include "bake.h"



namespace driver
{
    // what a command line asks of a bake
    struct BakeOptions
    {
        Bake bake;
        // whether an option was taken that asks for a library
        bool asked{false};
        // the first option taken
        std::string first;
        // what is wrong with a value taken, the first such
        std::string problem;
    };

    // takes one of a bake's options at argv[i], with its value when it has one: after = for a long name, or
    // the next argument. Gives the number of arguments taken, 0 when argv[i] is no option of a bake
    int take_bake_option(int argc, char ** argv, int & i, BakeOptions & options);

    // what is wrong with the options taken as a whole, or nothing
    std::string check(BakeOptions const & options);

    void print_bake_usage(std::ostream & out);
}
