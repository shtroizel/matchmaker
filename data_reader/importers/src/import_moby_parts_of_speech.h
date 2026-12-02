#pragma once

#include <string>

#include <Import.h>



// a word per line and, after a backslash, a code for each of its parts of speech, ! standing for n
bool import_moby_parts_of_speech(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);
