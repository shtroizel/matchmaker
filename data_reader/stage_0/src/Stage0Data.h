#pragma once

#ifdef MATCHABLE_OMIT_BY_INDEX
matchable with by_index required for stage 0 reader
#endif

#include <matchable/matchable_fwd.h>
#include <matchable/matchable.h>

#include <deque>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include <matchmaker/data_reader_common.h>
#include <matchmaker/parts_of_speech.h>

#include <SerialTask.h>



namespace Stage0Data
{
    MATCHABLE(Encountered, Yes)

    MATCHABLE(
        word_attribute,
        invisible_ascii,
        matchable_symbols,
        unmatchable_symbols,
        name,
        male_name,
        female_name,
        place,
        compound,
        acronym,
        phrase
    )



    // ******* data **************

    std::string & data_dir();
    // the folder of the datasets the importers wrote from the data directory
    std::string & datasets_dir();
    std::string & book_vocab_dir();
    std::string & output_dir();
    std::string & leaves_filename();
    // the most words in a leaf (leaf_cuts.h)
    int & leaf_budget();

    dictionary_usage::Type & dictionary_mode();
    bool adds_words(SerialTask::Type task);

    // the tasks that read sources, in the order they run: sources that add words, then sources that only
    // annotate, so they see all the words (each in SerialTask order); unselected books are left out
    std::vector<SerialTask::Type> reading_order();

    // the attributes a leaf header holds for a word, in the order it declares them
    std::vector<word_attribute::Type> const & saved_attributes();

    // a word the reader keeps
    struct Word
    {
        std::string spelling;
        parts_of_speech::Flags pos;
        // the saved attributes the word has, in the order its sources set them, which is the order its
        // leaf header gives them in
        std::vector<word_attribute::Type> attributes;
    };

    // The word table: every word kept, each once. An index is a word's place in term order
    // (word_order.h), so a word added moves the words after it up by one. count(), at(), lookup() and
    // lookup_any_case() answer as the library's mm_ functions of those names do
    class WordTable
    {
    public:
        // the word of that spelling, or nullptr
        Word * find(std::string const & spelling);

        // the word of that spelling, added when new
        Word & add(std::string const & spelling);

        int count() const;

        // the word at an index within [0, count())
        Word const & at(int index) const;

        // the index of the word of that spelling, or, with found false, the index it would have
        int lookup(std::string const & spelling, bool & found) const;

        // the case forms of a word, which sit together: the index of the first, or the index such a
        // form would have, and how many there are
        void lookup_any_case(std::string const & word, int & start, int & length) const;

    private:
        std::vector<Word const *> const & in_term_order() const;

        // the words in the order they were added
        std::deque<Word> word_list;
        std::unordered_map<std::string, size_t> positions;
        // the words in term order, sorted again once words were added
        mutable std::vector<Word const *> term_order;
    };

    WordTable & words();

    // ***************************







    // ******* functions **************

    void update_word_attribute(word_attribute::Flags & flags, int ch);

    void add_book_vocab(
        std::string const & word,
        word_attribute::Flags const & wsf,
        SerialTask::Type task,
        FILE * vocab_file,
        std::map<std::string, Encountered::Type> & encounters
    );

    void add_word(
        std::string const & word,
        word_attribute::Flags const & wsf,
        SerialTask::Type task
    );

    void add_word(
        std::string const & word,
        word_attribute::Flags const & wsf,
        SerialTask::Type task,
        parts_of_speech::Flags const & pos_flags
    );

    // the sum of a word's letters, a and A counting 1 and z and Z 26
    int ordinal_summation(std::string const & word);

    // ********************************
}
