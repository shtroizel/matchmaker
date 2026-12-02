#pragma once

#include <functional>
#include <string>

#include <matchable/matchable.h>
#include <matchable/matchable_fwd.h>

#include <dataset.h>



// the datasets the importers write, each with the source file it is read from
MATCHABLE_FWD(Import)

// fills the contributions from the bytes of the import's file; false with an error for bytes it can't read
using import_func = std::function<
    bool (Import::Type, std::string const & input, dataset::Contributions &, std::string & error)
>;

PROPERTYx5_MATCHABLE(
    import_func, run,
    std::string, file,
    word_flag::Type, flags,
    std::string, source,
    std::string, license,

    Import,

    crumbs_mns_keys,
    crumbs_mns_key_mns_definitions,
    moby_mns_words_mns_single,
    moby_mns_words_mns_compound,
    moby_mns_words_mns_common,
    moby_mns_words_mns_names,
    moby_mns_words_mns_names_mns_f,
    moby_mns_words_mns_names_mns_m,
    moby_mns_words_mns_places,
    moby_mns_words_mns_crosswd,
    moby_mns_words_mns_crswd_mns_d,
    moby_mns_words_mns_acronyms,
    moby_mns_thesaurus,
    moby_mns_parts_mns_of_mns_speech,
    fallows
)
