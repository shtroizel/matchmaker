#pragma once

#include <string>

#include <Import.h>



// every field of a line is a word, and the line's first word gets the others as synonyms
bool import_moby_thesaurus(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);
