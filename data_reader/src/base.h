#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include <matchmaker/data_reader_common.h>

#include <dataset.h>
#include <SerialTask.h>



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
        // a dataset's words with their links, from the reading of a dataset that has links or is walled
        dataset::Contributions kept;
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


    // the base the reader builds from: its name and its entries in listed order
    std::string & name();
    std::vector<Entry> & entries();

    // the entry of that name
    Entry & entry(std::string const & name);

    using Run = std::function<void (SerialTask::Type)>;

    // Has run() run the tasks that read the entries for their words: the entries that add words in
    // listed order, then the datasets that only annotate, in listed order, so they see every word. A
    // book's tasks are the ones declared for it ahead of saving matchables, and a dataset's is reading
    void read(Run const & run);

    // has run() run linking for each dataset reading kept, in listed order
    void link(Run const & run);
}
