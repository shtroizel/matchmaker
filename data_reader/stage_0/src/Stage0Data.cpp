#include <Stage0Data.h>

#include <algorithm>
#include <iostream>

#include <matchmaker/word_order.h>

#include <SerialTask.h>



namespace Stage0Data
{
    Word * WordTable::find(std::string const & spelling)
    {
        auto const found = positions.find(spelling);
        return found == positions.end() ? nullptr : &word_list[found->second];
    }



    Word & WordTable::add(std::string const & spelling)
    {
        if (Word * const word = find(spelling))
            return *word;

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

        positions.emplace(spelling, word_list.size());
        word_list.emplace_back();
        word_list.back().spelling = spelling;
        return word_list.back();
    }



    int WordTable::count() const
    {
        return static_cast<int>(word_list.size());
    }



    Word const & WordTable::at(int index) const
    {
        return *in_term_order()[index];
    }



    int WordTable::lookup(std::string const & spelling, bool & found) const
    {
        auto const & terms = in_term_order();
        auto const place = std::lower_bound(
            terms.begin(), terms.end(), spelling,
            [](Word const * term, std::string const & s) { return mm_word_less(term->spelling, s); }
        );
        found = place != terms.end() && (*place)->spelling == spelling;
        return static_cast<int>(place - terms.begin());
    }



    void WordTable::lookup_any_case(std::string const & word, int & start, int & length) const
    {
        // the words are in key order, so the case forms of a word sit together
        auto const & terms = in_term_order();
        auto const key_order =
            [](std::string const & l, std::string const & r)
            {
                return mm_word_key_compare(l.data(), l.size(), r.data(), r.size());
            };
        auto const first = std::lower_bound(
            terms.begin(), terms.end(), word,
            [&](Word const * term, std::string const & w) { return key_order(term->spelling, w) < 0; }
        );
        auto const end = std::upper_bound(
            first, terms.end(), word,
            [&](std::string const & w, Word const * term) { return key_order(w, term->spelling) < 0; }
        );
        start = static_cast<int>(first - terms.begin());
        length = static_cast<int>(end - first);
    }



    std::vector<Word const *> const & WordTable::in_term_order() const
    {
        // words are only added, so the order is that of the table while the two are of one size
        if (term_order.size() != word_list.size())
        {
            term_order.clear();
            term_order.reserve(word_list.size());
            for (auto const & word : word_list)
                term_order.push_back(&word);
            std::sort(
                term_order.begin(), term_order.end(),
                [](Word const * l, Word const * r) { return mm_word_less(l->spelling, r->spelling); }
            );
        }
        return term_order;
    }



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

    WordTable & words()
    {
        static WordTable table;
        return table;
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
        Word * const kept = adds_words(task) ? &words().add(word) : words().find(word);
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
