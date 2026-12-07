// reader0_fixture <data dir> <datasets dir> <none|reduced|all> <work dir> <task>...
// Runs the named stage 0 reader tasks ("reading 3202", ...) over a data directory and the datasets written
// from it, in the order data_reader_stage_0 runs them, and prints each word kept, in term order, with its
// properties, then each book vocabulary written. With the task "saving matchables" it also saves, as the
// reader does last, and checks what was written against the words kept, and that the word table has them
// in strict term order with each word looking itself up.
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <matchable/matchable.h>

#include <matchmaker/data_reader_common.h>
#include <matchmaker/parts_of_speech.h>

#include <leaf_cuts.h>
#include <SerialTask.h>
#include <Stage0Data.h>

#include "lookup_checks.h"
#include "reader0_table.h"



namespace
{
    void run(SerialTask::Type task)
    {
        int const magic_number = 58;
        task.set_progress_steps(magic_number - task.as_string().length());
        if (!task.as_run())
        {
            std::cerr << "run function is null: " << task << std::endl;
            exit(1);
        }
        task.as_run()(task);
    }


    // the words kept, in term order
    std::vector<Stage0Data::Word const *> kept_words()
    {
        std::vector<Stage0Data::Word const *> words;
        for (int i = 0; i < Stage0Data::words().count(); ++i)
            words.push_back(&Stage0Data::words().at(i));
        return words;
    }


    std::string describe(Stage0Data::Word const & word)
    {
        std::string pos;
        for (auto const & part : parts_of_speech::variants_by_string())
            if (word.pos.is_set(part))
                pos += part.as_string();
        std::string attributes;
        for (auto const & attribute : word.attributes)
            attributes += " " + attribute.as_string();
        return "pos=" + pos + " os=" + std::to_string(Stage0Data::ordinal_summation(word.spelling)) +
               attributes;
    }


    std::vector<std::string> split_arguments(std::string const & text)
    {
        std::vector<std::string> arguments;
        size_t start = 0;
        while (true)
        {
            size_t const comma = text.find(',', start);
            std::string argument = text.substr(start, comma == std::string::npos ? std::string::npos
                                                                                  : comma - start);
            size_t const first = argument.find_first_not_of(" \n");
            size_t const last = argument.find_last_not_of(" \n");
            arguments.push_back(first == std::string::npos ? "" : argument.substr(first, last - first + 1));
            if (comma == std::string::npos)
                return arguments;
            start = comma + 1;
        }
    }


    // a saved leaf header: the variant names it declares (PROPERTYx<n>_MATCHABLE, GROW_MATCHABLE) and each
    // property value it sets (MATCHABLE_VARIANT_PROPERTY_VALUE and _VALUES, keyed by variant and property,
    // "[]" marking a vector property); statements may span lines
    struct SavedLeaf
    {
        std::vector<std::string> variants;
        std::map<std::pair<std::string, std::string>, std::string> values;
        std::vector<std::string> problems;
    };


    SavedLeaf read_saved(std::string const & path, std::string const & matchable_name)
    {
        SavedLeaf leaf;
        std::ifstream header{path};
        std::string const text{std::istreambuf_iterator<char>{header}, std::istreambuf_iterator<char>{}};
        size_t start = 0;
        while (start < text.size())
        {
            size_t const line_end = std::min(text.find('\n', start), text.size());
            size_t const open = text.find('(', start);
            size_t next = line_end + 1;
            if (open < line_end)
            {
                std::string const macro = text.substr(start, open - start);
                size_t const close = text.find(')', open);
                std::vector<std::string> const args =
                    split_arguments(text.substr(open + 1, close - open - 1));
                if (macro.starts_with("PROPERTYx") && macro.ends_with("_MATCHABLE"))
                {
                    auto const name = std::find(args.begin(), args.end(), matchable_name);
                    if (name == args.end())
                        leaf.problems.push_back(macro + " without " + matchable_name);
                    else
                        leaf.variants.insert(leaf.variants.end(), name + 1, args.end());
                }
                else if (macro == "GROW_MATCHABLE" || macro == "MATCHABLE_VARIANT_PROPERTY_VALUE" ||
                         macro == "MATCHABLE_VARIANT_PROPERTY_VALUES")
                {
                    size_t const minimum = macro == "GROW_MATCHABLE" ? 2 : 4;
                    if (args.size() < minimum || args[0] != matchable_name)
                        leaf.problems.push_back(macro + " for another matchable or too short");
                    else if (macro == "GROW_MATCHABLE")
                        leaf.variants.insert(leaf.variants.end(), args.begin() + 1, args.end());
                    else
                    {
                        bool const vector = macro == "MATCHABLE_VARIANT_PROPERTY_VALUES";
                        std::string value;
                        for (size_t i = 3; i < args.size(); ++i)
                            value += (i == 3 ? "" : ",") + args[i];
                        std::pair<std::string, std::string> key{args[1], args[2] + (vector ? "[]" : "")};
                        if (!vector && args.size() != 4)
                            leaf.problems.push_back(macro + " with more than one value");
                        else if (!leaf.values.emplace(key, value).second)
                            leaf.problems.push_back("value set twice: " + args[1] + " " + args[2]);
                    }
                }
                next = std::min(text.find('\n', close), text.size()) + 1;
            }
            start = next;
        }
        return leaf;
    }


    // checks what saving wrote against the words kept: the kept words in term order, cut by leaf_cuts.h at
    // the reader's budget, one header per leaf declaring exactly its words with exactly their property
    // values, no other headers, and a leaf list naming each leaf and its first word, in order
    int check_saved(std::filesystem::path const & work)
    {
        int problems = 0;
        size_t values = 0;

        lookup_checks::terms(
            table_lookups(),
            [&problems](std::string const & message)
            {
                if (++problems <= 20)
                    std::cerr << message << std::endl;
            }
        );

        // every kept word, with its variant and the values a header holds for it: each part of speech as
        // a 0 or a 1, the ordinal summation, and a 1 for each flag set
        struct Kept
        {
            std::string term;
            std::string variant;
            std::map<std::pair<std::string, std::string>, std::string> values;
        };
        std::vector<Kept> all;
        for (auto const * word : kept_words())
        {
            Kept k{word->spelling, "esc_" + matchable::escapable::escape_all(word->spelling), {}};
            std::string pos;
            for (auto const & part : parts_of_speech::variants_by_string())
                pos += std::string{pos.empty() ? "" : ","} + (word->pos.is_set(part) ? "1" : "0");
            k.values[{k.variant, "pos[]"}] = pos;
            k.values[{k.variant, "ordinal_summation"}] =
                std::to_string(Stage0Data::ordinal_summation(word->spelling));
            for (auto const & attribute : word->attributes)
                k.values[{k.variant, "is_" + attribute.as_string()}] = "1";
            all.push_back(k);
        }
        std::vector<std::string> terms;
        for (auto const & k : all)
            terms.push_back(k.term);
        leaf_cuts::Rule const rule = leaf_cuts::rule(Stage0Data::leaf_budget());
        std::vector<size_t> const starts = leaf_cuts::starts(terms, rule);

        std::set<std::string> expected_headers;
        std::vector<std::string> expected_list;
        for (size_t l = 0; l < starts.size(); ++l)
        {
            size_t const leaf_end = l + 1 < starts.size() ? starts[l + 1] : all.size();
            std::string const name = leaf_cuts::name(terms[starts[l]]);
            std::string const path = Stage0Data::output_dir() + "/" + name + "/" + name + ".h";
            expected_headers.insert(std::filesystem::path(path).lexically_normal().string());
            expected_list.push_back(name + " " + terms[starts[l]]);

            std::vector<std::string> kept;
            std::map<std::pair<std::string, std::string>, std::string> kept_values;
            for (size_t i = starts[l]; i < leaf_end; ++i)
            {
                kept.push_back(all[i].variant);
                kept_values.insert(all[i].values.begin(), all[i].values.end());
            }
            SavedLeaf saved = read_saved(path, "word_" + name);
            std::sort(kept.begin(), kept.end());
            std::sort(saved.variants.begin(), saved.variants.end());
            if (kept.empty() || saved.variants != kept)
                saved.problems.push_back(std::to_string(kept.size()) + " words kept, " +
                                         std::to_string(saved.variants.size()) + " variants saved");
            if (saved.values != kept_values)
            {
                size_t differ = 0;
                std::string first;
                for (auto const & [key, value] : kept_values)
                {
                    auto const found = saved.values.find(key);
                    if (found == saved.values.end() || found->second != value)
                    {
                        if (differ++ == 0)
                            first = key.first + " " + key.second + " kept " + value + ", saved " +
                                    (found == saved.values.end() ? "nothing" : found->second);
                    }
                }
                for (auto const & [key, value] : saved.values)
                    if (kept_values.count(key) == 0 && differ++ == 0)
                        first = key.first + " " + key.second + " saved " + value + ", kept nothing";
                saved.problems.push_back(std::to_string(differ) + " values differ, first: " + first);
            }
            for (auto const & problem : saved.problems)
                std::cerr << path << ": " << problem << std::endl;
            problems += saved.problems.size();
            values += kept_values.size();
        }

        std::set<std::string> headers;
        for (auto const & entry : std::filesystem::recursive_directory_iterator(work / "out"))
            if (entry.path().extension() == ".h")
                headers.insert(entry.path().lexically_normal().string());
        for (auto const & h : headers)
            if (expected_headers.count(h) == 0)
            {
                std::cerr << "header for no leaf with words: " << h << std::endl;
                ++problems;
            }
        for (auto const & h : expected_headers)
            if (headers.count(h) == 0)
            {
                std::cerr << "no header saved: " << h << std::endl;
                ++problems;
            }

        std::vector<std::string> listed;
        std::ifstream leaf_list{work / "leaf_list", std::ios::binary};
        for (std::string line; std::getline(leaf_list, line);)
            listed.push_back(line);
        if (listed != expected_list)
        {
            std::cerr << "leaf list: " << listed.size() << " lines, " << expected_list.size()
                      << " leaves expected" << std::endl;
            ++problems;
        }

        std::cout << "saved " << starts.size() << " leaves, " << all.size() << " words, " << values
                  << " values: " << (problems == 0 ? "ok" : "PROBLEMS") << "\n";
        return problems;
    }
}



int main(int argc, char ** argv)
{
    if (argc < 6)
    {
        std::cerr << "usage: " << argv[0] << " <data dir> <datasets dir> <none|reduced|all> <work dir>"
                  << " <task>..." << std::endl;
        return 2;
    }

    std::filesystem::path const work{argv[4]};
    std::filesystem::remove_all(work);
    std::filesystem::create_directories(work / "book_vocabulary");
    std::filesystem::create_directories(work / "out");

    Stage0Data::data_dir() = argv[1];
    Stage0Data::datasets_dir() = argv[2];
    Stage0Data::book_vocab_dir() = (work / "book_vocabulary").string();
    Stage0Data::output_dir() = (work / "out").string();
    Stage0Data::leaves_filename() = (work / "leaf_list").string();
    // LEAF_BUDGET, or a small budget so the fixture words fill several leaves
    char const * const budget = std::getenv("LEAF_BUDGET");
    Stage0Data::leaf_budget() = nullptr == budget ? 10 : std::atoi(budget);
    Stage0Data::dictionary_mode() = dictionary_usage::from_string(argv[3]);
    if (Stage0Data::dictionary_mode().is_nil())
    {
        std::cerr << "unknown dictionary usage: " << argv[3] << std::endl;
        return 2;
    }
    select_books("all");

    std::vector<SerialTask::Type> wanted;
    bool save = false;
    for (int i = 5; i < argc; ++i)
    {
        auto task = SerialTask::from_string(argv[i]);
        if (task.is_nil())
        {
            std::cerr << "unknown task: " << argv[i] << std::endl;
            return 2;
        }
        if (task == SerialTask::saving_spc_matchables::grab())
            save = true;
        else
            wanted.push_back(task);
    }

    // the reader's progress output goes to stderr, leaving stdout for the result
    auto * const out = std::cout.rdbuf(std::cerr.rdbuf());
    SerialTask::reset_progress();
    for (auto const & task : Stage0Data::reading_order())
        if (std::find(wanted.begin(), wanted.end(), task) != wanted.end())
            run(task);
    if (save)
        run(SerialTask::saving_spc_matchables::grab());
    std::cout.rdbuf(out);

    int const save_problems = save ? check_saved(work) : 0;

    for (auto const * word : kept_words())
        std::cout << "[" << word->spelling << "] " << describe(*word) << "\n";

    for (auto const & book : Buch::variants_by_index())
    {
        std::ifstream vocabulary{work / "book_vocabulary" / book.as_string() / "vocabulary"};
        if (!vocabulary)
            continue;
        std::cout << "vocabulary " << book << ":\n";
        for (std::string line; std::getline(vocabulary, line);)
            std::cout << "    [" << line << "]\n";
    }
    return save_problems == 0 ? 0 : 1;
}
