#pragma once

#include <string>

#include <Stage0Data.h>
#include <terms.h>

#include "lookup_checks.h"



// the stage 0 reader's word table as a dictionary for the checks of lookup_checks.h
inline lookup_checks::Dictionary table_lookups()
{
    Stage0Data::WordTable const & table = Stage0Data::words();
    return {
        [&table] { return table.count(); },
        [&table](int index) { return table.at(index).spelling; },
        [&table](std::string const & word, bool & found) { return table.lookup(word, found); },
        [&table](std::string const & word, int & start, int & length)
            { table.lookup_any_case(word, start, length); },
    };
}


// the same through the functions of terms.h, which the tasks after saving call
inline lookup_checks::Dictionary terms_lookups()
{
    return {
        [] { return mm_count(); },
        [](int index) { return std::string{mm_at(index, nullptr)}; },
        [](std::string const & word, bool & found) { return mm_lookup(word.c_str(), &found); },
        [](std::string const & word, int & start, int & length)
            { mm_lookup_any_case(word.c_str(), &start, &length); },
    };
}
