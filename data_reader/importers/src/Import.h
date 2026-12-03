#pragma once

#include <functional>
#include <string>

#include <matchable/matchable.h>
#include <matchable/matchable_fwd.h>

#include <dataset.h>
#include <encoding.h>



// the datasets the importers write. Each importer's header grows its own, each with the source file it is
// read from and, for a file that isn't UTF-8, the file's encoding
MATCHABLE_FWD(Import)

// fills the contributions from the text of the import's file as UTF-8; false with an error for text it
// can't read
using import_func = std::function<
    bool (Import::Type, std::string const & input, dataset::Contributions &, std::string & error)
>;

PROPERTYx6_MATCHABLE(
    import_func, run,
    std::string, file,
    Encoding::Type, encoding,
    word_flag::Type, flags,
    std::string, source,
    std::string, license,

    Import
)
