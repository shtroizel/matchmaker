#pragma once

#include <cstddef>
#include <deque>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <matchable/matchable.h>

#include <matchmaker/parts_of_speech.h>



MATCHABLE(word_flag, name, male_name, female_name, place, compound, acronym, phrase)


namespace dataset
{
    struct Word
    {
        std::string spelling;
        parts_of_speech::Flags pos;
        word_flag::Flags flags;
        std::vector<std::string> syn;
        std::vector<std::string> ant;
    };


    // whether all of the text's bytes are printable ASCII, 32 to 126
    bool printable(std::string const & text);

    // whether the spelling has a byte and none of its bytes is a control code, 0 to 31 or 127
    bool visible(std::string const & spelling);

    // appends each target the list lacks, in the order given
    void add_links(std::vector<std::string> & list, std::vector<std::string> const & targets);


    // what a dataset adds: words in the order they first came, each with its parts of speech, its flags and
    // its links by spelling to words the importer adds too
    class Contributions
    {
    public:
        // the word of that spelling, added when new; nullptr for a spelling that isn't visible, counted by
        // skipped() unless empty, and for one that its variant name doesn't spell back, kept by refused()
        Word * add(std::string const & spelling);

        // counts a spelling an importer passed over without adding it
        void skip();

        std::deque<Word> const & words() const;
        size_t skipped() const;
        std::string const & refused() const;

        // writes matchable text: the attributes, then the contributions matchable with a word per line
        bool save(
            std::string const & path,
            std::vector<std::pair<std::string, std::string>> const & attributes
        ) const;

    private:
        std::deque<Word> word_list;
        std::unordered_map<std::string, size_t> positions;
        size_t skipped_count{0};
        std::string refused_spelling;
    };
}
