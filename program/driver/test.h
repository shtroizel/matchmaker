#pragma once

#include <string>



/*
    A root's tests are installed with the program, in <root>/tests: the list ctest reads there,
    CTestTestfile.cmake, and the tools the tests start, in tools. Starting them compiles nothing. Each
    test's output is kept in <root>/tests/<test>/log/output until its next run, and a test that writes
    works in a root of its own, <root>/tests/<test>/work, which goes when the run ends unless the test
    failed.
*/

namespace driver
{
    // lists the tests of the root the program lies in on stdout, each with its labels, and gives the exit
    // status
    int list_tests();

    // Runs those tests, or the part named: the tests of a label, or the test of that name. Says a line per
    // test as it ends, then how many passed, failed and could not run, each of the last with what it needs.
    // Gives 0 when every test ran and passed, 1 when one failed, and 2 when none failed and some could not
    // run. With no jobs given, as many tests run at once as there are processors
    int test(std::string const & which, std::string const & jobs);
}
