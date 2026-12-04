#pragma once

#include <string>

#include <Import.h>
#include <moby_license.h>



// a word per line, each with the import's flags; compound only on a word with a hyphen or a space
bool import_word_list(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);

#define MOBY_WORD_LIST(list, name)                                                                         \
    GROW_MATCHABLE(Import, moby_mns_word_mns_##list)                                                       \
    MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_word_mns_##list, run, &import_word_list)             \
    MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_word_mns_##list, file, "3201/files/" name)           \
    MATCHABLE_VARIANT_PROPERTY_VALUE(                                                                      \
        Import, moby_mns_word_mns_##list, source,                                                          \
        "Moby Word II by Grady Ward, " name " (Project Gutenberg etext 3201)"                              \
    )                                                                                                      \
    MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_word_mns_##list, license, moby_license)

MOBY_WORD_LIST(single, "SINGLE.TXT")
MOBY_WORD_LIST(compound, "COMPOUND.TXT")
MOBY_WORD_LIST(common, "COMMON.TXT")
MOBY_WORD_LIST(names, "NAMES.TXT")
MOBY_WORD_LIST(female_mns_names, "NAMES-F.TXT")
MOBY_WORD_LIST(male_mns_names, "NAMES-M.TXT")
MOBY_WORD_LIST(places, "PLACES.TXT")
MOBY_WORD_LIST(crosswords, "CROSSWD.TXT")
MOBY_WORD_LIST(crosswords_mns_delta, "CRSWD-D.TXT")
MOBY_WORD_LIST(acronyms, "ACRONYMS.TXT")

#undef MOBY_WORD_LIST

MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, moby_mns_word_mns_compound, encoding, Encoding::mac_mns_roman::grab()
)
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, moby_mns_word_mns_names, encoding, Encoding::code_mns_page_mns_437::grab()
)
MATCHABLE_VARIANT_PROPERTY_VALUES(Import, moby_mns_word_mns_compound, flags, word_flag::compound::grab())
MATCHABLE_VARIANT_PROPERTY_VALUES(Import, moby_mns_word_mns_names, flags, word_flag::name::grab())
MATCHABLE_VARIANT_PROPERTY_VALUES(
    Import, moby_mns_word_mns_female_mns_names, flags,
    word_flag::name::grab(), word_flag::female_name::grab()
)
MATCHABLE_VARIANT_PROPERTY_VALUES(
    Import, moby_mns_word_mns_male_mns_names, flags,
    word_flag::name::grab(), word_flag::male_name::grab()
)
MATCHABLE_VARIANT_PROPERTY_VALUES(Import, moby_mns_word_mns_places, flags, word_flag::place::grab())
MATCHABLE_VARIANT_PROPERTY_VALUES(Import, moby_mns_word_mns_acronyms, flags, word_flag::acronym::grab())
