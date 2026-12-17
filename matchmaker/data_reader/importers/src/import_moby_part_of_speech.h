#pragma once

#include <string>

#include <Import.h>
#include <moby.h>



// a word per line and, after a backslash, a code for each of its parts of speech, ! standing for n
bool import_moby_part_of_speech(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);

GROW_MATCHABLE(Import, moby_mns_part_mns_of_mns_speech)
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, moby_mns_part_mns_of_mns_speech, run, &import_moby_part_of_speech
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_part_mns_of_mns_speech, file, "3203/files/mobypos.txt")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, moby_mns_part_mns_of_mns_speech, encoding, Encoding::mac_mns_roman::grab()
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_part_mns_of_mns_speech, title, "Moby Part-of-Speech II")
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_part_mns_of_mns_speech, author, moby_author)
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, moby_mns_part_mns_of_mns_speech, source, "mobypos.txt of Project Gutenberg etext 3203"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_part_mns_of_mns_speech, license, moby_license)
