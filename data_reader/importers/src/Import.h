#pragma once

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include <matchable/matchable.h>
#include <matchable/matchable_fwd.h>

#include <dataset.h>
#include <encoding.h>



// the datasets the importers write. Each importer's header grows its own, each with the source file it is
// read from and, for a file that isn't UTF-8, the file's encoding, and with what the dataset says of
// itself: its title, its author, where its data came from and its license
MATCHABLE_FWD(Import)

// fills the contributions from the text of the import's file as UTF-8; false with an error for text it
// can't read
using import_func = std::function<
    bool (Import::Type, std::string const & input, dataset::Contributions &, std::string & error)
>;

PROPERTYx8_MATCHABLE(
    import_func, run,
    std::string, file,
    Encoding::Type, encoding,
    word_flag::Type, flags,
    std::string, title,
    std::string, author,
    std::string, source,
    std::string, license,

    Import
)

// the attributes a dataset is written under: its name, then the title, author, source and license its
// import states, each left out when the import doesn't state it
inline std::vector<std::pair<std::string, std::string>> dataset_attributes(Import::Type import)
{
    std::vector<std::pair<std::string, std::string>> attributes{{"dataset", import.as_string()}};
    auto const add =
        [&](std::string const & key, std::string const & value)
        {
            if (!value.empty())
                attributes.emplace_back(key, value);
        };
    add("title", import.as_title());
    add("author", import.as_author());
    add("source", import.as_source());
    add("license", import.as_license());
    return attributes;
}
