#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include <matchmaker/data_reader_common.h>



// A base lists what a library is built from. Its file is matchable text with one matchable, base, whose
// names are strings: an entry per line, the name of a dataset or of a book, in the order the entries are
// read in. Its base attribute is the base's name
namespace base
{
    struct Entry
    {
        std::string name;
        // the book of that name; nil for a dataset
        Buch::Type book;
        // a dataset's file
        std::filesystem::path dataset;
        // a dataset that adds no word: it gives its parts of speech, flags and links to the words the
        // other entries supply
        bool annotate_only{false};
        // a dataset whose words take links from it alone
        bool wall{false};
    };


    // Reads the base in a file: its name, and its entries in the order it lists them. A name is a
    // dataset's when a file of the datasets directory or of the data directory has it, and a book's when
    // the reader knows a book by it. False with the reason, and nothing changed, for a file that is no
    // base, for a name that is neither's or both's, and for a mark on a book
    bool load(
        std::string const & path,
        std::string const & data_dir,
        std::string const & datasets_dir,
        std::string & name,
        std::vector<Entry> & entries,
        std::string & error
    );
}
