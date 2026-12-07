#pragma once

#ifdef MATCHABLE_OMIT_BY_INDEX
matchable with by_index required for stage 0 reader
#endif

#include <matchable/matchable_fwd.h>
#include <matchable/matchable.h>

#include <deque>
#include <map>
#include <string>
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

    // the word table: every word kept, each once, in the order the reader first met them
    std::deque<Word> const & words();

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
