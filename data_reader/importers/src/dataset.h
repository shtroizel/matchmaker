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

    // appends each target the list lacks, in the order given
    void add_links(std::vector<std::string> & list, std::vector<std::string> const & targets);


    // what a dataset adds: words in the order they first came, each with its parts of speech, its flags and
    // its links by spelling to words the importer adds too
    class Contributions
    {
    public:
        // the word of that spelling, added when new; nullptr for an empty spelling, and for one that can't
        // be a word: one with a control code, 0 to 31 or 127, or one that its variant name doesn't spell
        // back. The line is the one the spelling stands on in its source, 0 for a source not read by lines
        Word * add(std::string const & spelling, size_t line = 0);

        std::deque<Word> const & words() const;

        // why the first spelling that can't be a word can't, after its line; empty when none was refused
        std::string const & refusal() const;

        // writes matchable text: the attributes, then the contributions matchable with a word per line
        bool save(
            std::string const & path,
            std::vector<std::pair<std::string, std::string>> const & attributes
        ) const;

    private:
        std::deque<Word> word_list;
        std::unordered_map<std::string, size_t> positions;
        std::string first_refusal;
    };
}
