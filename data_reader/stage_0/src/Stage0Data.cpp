#include <Stage0Data.h>

#include <algorithm>
#include <iostream>
#include <unordered_map>

#include <SerialTask.h>



namespace
{
    std::deque<Stage0Data::Word> & word_table()
    {
        static std::deque<Stage0Data::Word> table;
        return table;
    }



    // the word of that spelling; when the table has none, a new one if create is true, else nullptr
    Stage0Data::Word * lookup(std::string const & spelling, bool create)
    {
        static std::unordered_map<std::string, size_t> positions;

        auto const found = positions.find(spelling);
        if (found != positions.end())
            return &word_table()[found->second];

        if (!create)
            return nullptr;

        // a word's variant name must spell it back
        std::string const escaped = "esc_" + matchable::escapable::escape_all(spelling);
        if (matchable::escapable::unescape_all(escaped) != spelling)
        {
            std::cout << "matchable::escapable::escape_all() FAILED!" << std::endl;
            std::cout << "  escaped: " << escaped << std::endl;
            std::cout << "unescaped: " << matchable::escapable::unescape_all(escaped) << std::endl;
            std::cout << "     term: " << spelling << std::endl;
            abort();
        }

        positions.emplace(spelling, word_table().size());
        word_table().emplace_back();
        word_table().back().spelling = spelling;
        return &word_table().back();
    }
}



namespace Stage0Data
{
    std::string & data_dir() { static std::string s; return s; }
    std::string & datasets_dir() { static std::string s; return s; }
    std::string & book_vocab_dir() { static std::string s; return s; }
    std::string & output_dir() { static std::string s; return s; }
    std::string & leaves_filename() { static std::string s; return s; }
    int & leaf_budget() { static int budget{170}; return budget; }

    dictionary_usage::Type & dictionary_mode() { static dictionary_usage::Type mode; return mode; }

    bool adds_words(SerialTask::Type task)
    {
        return !SerialTask::book_of(task).is_nil()
            || task == SerialTask::saving_spc_matchables::grab()
            || dictionary_mode() == dictionary_usage::all::grab()
            || (
                dictionary_mode() == dictionary_usage::reduced::grab()
                && !MATCHABLE_INSTANCE_IN(
                    SerialTask,
                    task,
                    reading_spc_3201_spc__parl_SINGLE_parr_,
                    reading_spc_3201_spc__parl_COMPOUND_parr_
                )
            );
    }

    std::vector<SerialTask::Type> reading_order()
    {
        std::vector<SerialTask::Type> adding;
        std::vector<SerialTask::Type> annotating;
        for (auto const & task : SerialTask::variants_by_index())
        {
            if (task == SerialTask::saving_spc_matchables::grab())
                continue;
            if (!SerialTask::book_of(task).is_nil() && !selected_books().is_set(SerialTask::book_of(task)))
                continue;
            if (adds_words(task))
                adding.push_back(task);
            else
                annotating.push_back(task);
        }
        adding.insert(adding.end(), annotating.begin(), annotating.end());
        return adding;
    }

    std::vector<word_attribute::Type> const & saved_attributes()
    {
        static std::vector<word_attribute::Type> const attributes{
            word_attribute::name::grab(),
            word_attribute::male_name::grab(),
            word_attribute::female_name::grab(),
            word_attribute::place::grab(),
            word_attribute::compound::grab(),
            word_attribute::acronym::grab(),
            word_attribute::phrase::grab()
        };
        return attributes;
    }

    std::deque<Word> const & words()
    {
        return word_table();
    }



    void add_book_vocab(
        std::string const & word,
        word_attribute::Flags const & wsf,
        SerialTask::Type task,
        FILE * vocab_file,
        std::map<std::string, Encountered::Type> & encounters
    )
    {
        if (!word.empty() && encounters[word].is_nil())
        {
            encounters[word] = Encountered::Yes::grab();

            if (fputs(word.c_str(), vocab_file) == EOF || fputs("\n", vocab_file) == EOF)
            {
                std::cout << "add_book_vocab() --> failed to write to vocab_file!" << std::endl;
                abort();
            }

            add_word(word, wsf, task);
        }
    }



    void add_word(
        std::string const & word,
        word_attribute::Flags const & wsf,
        SerialTask::Type task
    )
    {
        static parts_of_speech::Flags const empty_pos_flags;
        add_word(word, wsf, task, empty_pos_flags);
    }



    void add_word(
        std::string const & word,
        word_attribute::Flags const & wsf,
        SerialTask::Type task,
        parts_of_speech::Flags const & pos_flags
    )
    {
        if (word.empty() || wsf.is_set(word_attribute::invisible_ascii::grab()))
            return;

        // a source that only annotates adds no word
        Word * const kept = lookup(word, adds_words(task));
        if (nullptr == kept)
            return;

        // parts of speech, merged across sources
        for (auto const & part : pos_flags.currently_set())
            kept->pos.set(part);

        for (auto const & attribute : saved_attributes())
        {
            auto const & has = kept->attributes;
            if (wsf.is_set(attribute) && std::find(has.begin(), has.end(), attribute) == has.end())
                kept->attributes.push_back(attribute);
        }
    }



    int ordinal_summation(std::string const & word)
    {
        int sum{0};
        for (char const ch : word)
        {
            int letter{ch};
            if (letter > 96)
                letter -= 96;
            else if (letter > 64)
                letter -= 64;

            if (letter >= 1 && letter <= 26)
                sum += letter;
        }
        return sum;
    }


    void update_word_attribute(word_attribute::Flags & flags, int ch)
    {
        if (ch < 32 || ch > 126)
        {
            flags.set(word_attribute::invisible_ascii::grab());
        }
        else
        {
            // if not letter, #, or _
            if ((ch < 'A' || (ch > 'Z' && ch < 'a') || ch > 'z') && !(ch > 47 && ch < 58) && ch != 95)
            {
                bool found{false};
                for (auto const & [code, symbol] : matchable::escapable::code_symbol_pairs())
                {
                    if (symbol.length() > 0 && symbol[0] == ch)
                    {
                        found = true;
                        break;
                    }
                }
                if (found)
                {
                    flags.set(word_attribute::matchable_symbols::grab());
                }
                else
                {
                    std::cout << "unmatchable symbol: " << std::string(1, (char) ch) << std::endl;
                    flags.set(word_attribute::unmatchable_symbols::grab());
                }
            }
        }
    }
}
