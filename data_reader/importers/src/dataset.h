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
    // a word of a dataset; its synonyms and antonyms are positions of words of the same dataset
    struct Word
    {
        std::string spelling;
        parts_of_speech::Flags pos;
        word_flag::Flags flags;
        std::vector<int> syn;
        std::vector<int> ant;
    };


    // whether all of the text's bytes are printable ASCII, 32 to 126
    bool printable(std::string const & text);

    // appends each target the list lacks, in the order given
    void add_links(std::vector<int> & list, std::vector<int> const & targets);


    // what a dataset adds: words in the order they first came, each with its parts of speech, its flags and
    // its links to words among them
    class Contributions
    {
    public:
        // the position of the word of that spelling, added when new; -1 for an empty spelling, and for one
        // that can't be a word: one with a control code, 0 to 31 or 127, or one that its variant name
        // doesn't spell back. The line is the one the spelling stands on in its source, 0 for a source
        // not read by lines
        int add(std::string const & spelling, size_t line = 0);

        // the position of the word of that spelling, -1 for a spelling these contributions lack
        int position(std::string const & spelling) const;

        // the word at a position add() gave
        Word & operator[](int position);

        std::deque<Word> const & words() const;

        // why the first spelling that can't be a word can't, after its line; empty when none was refused
        std::string const & refusal() const;

        // writes matchable text: the attributes, then the contributions matchable with a word per line,
        // its links by spelling; false, with nothing written, when a link is no position of a word
        bool save(
            std::string const & path,
            std::vector<std::pair<std::string, std::string>> const & attributes
        ) const;

        // reads the file save() wrote in place of what these contributions held, and gives its attributes;
        // false with an error, and nothing changed, for a file that is no dataset. A dataset's file has
        // the name its dataset attribute states
        bool load(
            std::string const & path,
            std::vector<std::pair<std::string, std::string>> & attributes,
            std::string & error
        );

    private:
        std::deque<Word> word_list;
        std::unordered_map<std::string, int> positions;
        std::string first_refusal;
    };


    // A dataset's file as it is written by hand: a dataset of its own, which holds one contributions
    // matchable, or a fork, whose parent attribute names its parent dataset and the SHA-256 of the parent's
    // baked file, and which holds a contributions and a corrections matchable of the same properties. A
    // correction with no values removes its word, a 1 removes that part of speech or flag, and a link
    // removes that link both ways, so a correction lists a link from both of its words
    struct Collection
    {
        std::vector<std::pair<std::string, std::string>> attributes;
        // the parent's name and the SHA-256 of its baked file, both empty for a dataset of its own
        std::string parent;
        std::string parent_sha256;
        Contributions contributions;
        Contributions corrections;

        // reads the file in place of what the collection held; false with an error, and nothing changed,
        // for a file that is neither a dataset nor a fork. A file has the name its dataset attribute states
        bool load(std::string const & path, std::string & error);
    };
}
