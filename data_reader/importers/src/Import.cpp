#include <Import.h>

#include <import_crumbs_keys.h>
#include <import_fallows.h>
#include <import_moby_parts_of_speech.h>
#include <import_moby_thesaurus.h>
#include <import_word_list.h>



#define MOBY_LICENSE "public domain by grant from the author, January 2001"

#define MOBY_WORD_LIST(list, name)                                                                         \
    MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_words_mns_##list, run, &import_word_list)            \
    MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_words_mns_##list, file, "3201/files/" name)          \
    MATCHABLE_VARIANT_PROPERTY_VALUE(                                                                      \
        Import, moby_mns_words_mns_##list, source,                                                         \
        "Moby Word II by Grady Ward, " name " (Project Gutenberg etext 3201)"                              \
    )                                                                                                      \
    MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_words_mns_##list, license, MOBY_LICENSE)

MOBY_WORD_LIST(single, "SINGLE.TXT")
MOBY_WORD_LIST(compound, "COMPOUND.TXT")
MOBY_WORD_LIST(common, "COMMON.TXT")
MOBY_WORD_LIST(names, "NAMES.TXT")
MOBY_WORD_LIST(names_mns_f, "NAMES-F.TXT")
MOBY_WORD_LIST(names_mns_m, "NAMES-M.TXT")
MOBY_WORD_LIST(places, "PLACES.TXT")
MOBY_WORD_LIST(crosswd, "CROSSWD.TXT")
MOBY_WORD_LIST(crswd_mns_d, "CRSWD-D.TXT")
MOBY_WORD_LIST(acronyms, "ACRONYMS.TXT")

MATCHABLE_VARIANT_PROPERTY_VALUES(Import, moby_mns_words_mns_compound, flags, word_flag::compound::grab())
MATCHABLE_VARIANT_PROPERTY_VALUES(Import, moby_mns_words_mns_names, flags, word_flag::name::grab())
MATCHABLE_VARIANT_PROPERTY_VALUES(
    Import, moby_mns_words_mns_names_mns_f, flags, word_flag::name::grab(), word_flag::female_name::grab()
)
MATCHABLE_VARIANT_PROPERTY_VALUES(
    Import, moby_mns_words_mns_names_mns_m, flags, word_flag::name::grab(), word_flag::male_name::grab()
)
MATCHABLE_VARIANT_PROPERTY_VALUES(Import, moby_mns_words_mns_places, flags, word_flag::place::grab())
MATCHABLE_VARIANT_PROPERTY_VALUES(Import, moby_mns_words_mns_acronyms, flags, word_flag::acronym::grab())

MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_thesaurus, run, &import_moby_thesaurus)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_thesaurus, file, "3202/files/mthesaur.txt")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, moby_mns_thesaurus, source,
    "Moby Thesaurus II by Grady Ward, mthesaur.txt (Project Gutenberg etext 3202)"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_thesaurus, license, MOBY_LICENSE)

MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, moby_mns_parts_mns_of_mns_speech, run, &import_moby_parts_of_speech
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_parts_mns_of_mns_speech, file, "3203/files/mobypos.txt")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, moby_mns_parts_mns_of_mns_speech, source,
    "Moby Part-of-Speech II by Grady Ward, mobypos.txt (Project Gutenberg etext 3203)"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, moby_mns_parts_mns_of_mns_speech, license, MOBY_LICENSE)

MATCHABLE_VARIANT_PROPERTY_VALUE(Import, fallows, run, &import_fallows)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, fallows, file, "51155/51155-0.txt")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Import, fallows, source,
    "A Complete Dictionary of Synonyms and Antonyms by Samuel Fallows (Project Gutenberg ebook 51155)"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, fallows, license, "Project Gutenberg License")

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
