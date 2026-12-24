#pragma once

#include <iosfwd>
#include <string>

#include "bake.h"



namespace driver
{
    // what a command line asks of a fill, of the root's tests and of a bake
    struct BakeOptions
    {
        Bake bake;
        // the origin of a fill, when one is asked for
        std::filesystem::path fill;
        // whether --test was taken, which runs the root's tests, and the part of them it named, if any
        bool test{false};
        std::string test_which;
        // whether --tests was taken with no value, which lists the root's tests
        bool list_tests{false};
        // whether --bake was taken, which asks for a library
        bool asked{false};
        // the first option taken that is for a library alone
        std::string first;
        // whether --jobs was taken, which is for a library or for the tests
        bool jobs{false};
        // what is wrong with a value taken, the first such
        std::string problem;
    };

    // takes one of these options at argv[i], with its value when it has one: after = for a long name, or
    // the next argument. Gives the number of arguments taken, 0 when argv[i] is none of them
    int take_bake_option(int argc, char ** argv, int & i, BakeOptions & options);

    // what is wrong with the options taken as a whole, or nothing
    std::string check(BakeOptions const & options);

    void print_bake_usage(std::ostream & out);
}
