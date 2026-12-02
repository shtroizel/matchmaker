#pragma once

#include <string>

#include <Import.h>



// the lines under Term, Syn and Ant marks: terms with their synonyms and antonyms, each of them a word
bool import_crumbs_keys(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);

// the lines under Def marks, each a word
bool import_crumbs_key_definitions(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);
