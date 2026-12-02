#pragma once

#include <string>

#include <Import.h>
#include <moby_license.h>



// every field of a line is a word, and the line's first word gets the others as synonyms
bool import_moby_thesaurus(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);

GROW_MATCHABLE(Import, moby_mns_thesaurus)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_thesaurus, run, &import_moby_thesaurus)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_thesaurus, file, "3202/files/mthesaur.txt")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, moby_mns_thesaurus, source,
    "Moby Thesaurus II by Grady Ward, mthesaur.txt (Project Gutenberg etext 3202)"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_thesaurus, license, moby_license)
