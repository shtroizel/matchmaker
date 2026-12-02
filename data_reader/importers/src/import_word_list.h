#pragma once

#include <string>

#include <Import.h>



// a word per line, each with the import's flags; compound only on a word with a hyphen or a space
bool import_word_list(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);
