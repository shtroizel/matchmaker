#pragma once

#include <functional>
#include <string>

#include <matchable/matchable.h>
#include <matchable/matchable_fwd.h>

#include <dataset.h>



// the datasets the importers write. Each importer's header grows its own, each with the source file it is
// read from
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

    Import
)
