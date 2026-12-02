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

GROW_MATCHABLE(Import, crumbs_mns_keys, crumbs_mns_key_mns_definitions)

MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_keys, run, &import_crumbs_keys)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_keys, file, "Crumbs/keys/keys")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, crumbs_mns_keys, source, "Crumbs, keys/keys: the key terms with their synonyms and antonyms"
)

MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, crumbs_mns_key_mns_definitions, run, &import_crumbs_key_definitions
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, crumbs_mns_key_mns_definitions, file, "Crumbs/keys/keys")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, crumbs_mns_key_mns_definitions, source,
    "Crumbs, keys/keys: the words of the key terms' definitions"
)
