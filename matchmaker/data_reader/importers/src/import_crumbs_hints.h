#pragma once

#include <string>

#include <Import.h>



// the lines under Term, Syn and Ant marks: terms with their synonyms and antonyms, each of them a word
bool import_crumbs_hints(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);

// the lines under Def marks, each a word
bool import_crumbs_hint_definitions(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);

// the hints file names no writer and no license
inline constexpr char const * crumbs_hints_author{"unknown"};
inline constexpr char const * crumbs_hints_license{
    "none stated; published anonymously with requests to save and spread"
};

GROW_MATCHABLE(Import, crumbs_mns_hints, crumbs_mns_hint_mns_definitions)

MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_hints, run, &import_crumbs_hints)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_hints, file, "Crumbs/hints/hints")
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_hints, title, "Crumbs Hints")
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_hints, author, crumbs_hints_author)
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, crumbs_mns_hints, source, "Crumbs, hints/hints: the hint terms with their synonyms and antonyms"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_hints, license, crumbs_hints_license)

MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, crumbs_mns_hint_mns_definitions, run, &import_crumbs_hint_definitions
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_hint_mns_definitions, file, "Crumbs/hints/hints")
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_hint_mns_definitions, title, "Crumbs Hint Definitions")
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_hint_mns_definitions, author, crumbs_hints_author)
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, crumbs_mns_hint_mns_definitions, source,
    "Crumbs, hints/hints: the words of the hint terms' definitions"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_hint_mns_definitions, license, crumbs_hints_license)
