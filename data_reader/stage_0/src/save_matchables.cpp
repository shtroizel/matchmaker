#include <save_matchables.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include <matchable/MatchableMaker.h>

#include <matchmaker/parts_of_speech.h>
#include <matchmaker/word_order.h>

#include <leaf_cuts.h>
#include <read_datasets.h>
#include <SerialTask.h>
#include <Stage0Data.h>



namespace
{
    // a word as a variant of its leaf, with the values its header holds: each part of speech as a 0 or a
    // 1, the ordinal summation, and a 1 for each attribute the word has
    matchable::MatchableVariant variant_of(Stage0Data::Word const & word)
    {
        matchable::MatchableVariant variant;
        variant.variant_name = "esc_" + matchable::escapable::escape_all(word.spelling);

        std::vector<std::string> pos;
        for (auto const & part : parts_of_speech::variants_by_string())
            pos.push_back(word.pos.is_set(part) ? "1" : "0");
        variant.properties.emplace_back("pos", "", pos);

        variant.properties.emplace_back(
            "ordinal_summation",
            std::to_string(Stage0Data::ordinal_summation(word.spelling)),
            std::vector<std::string>{}
        );

        for (auto const & attribute : word.attributes)
            variant.properties.emplace_back("is_" + attribute.as_string(), "1", std::vector<std::string>{});

        return variant;
    }
}



void save_matchables(SerialTask::Type task)
{
    // the dataset written by hand, which is kept with the data, adds its words in every mode
    read_dataset(std::filesystem::path{Stage0Data::data_dir()} / "shtroizel", task);

    // every word kept, in term order
    std::vector<Stage0Data::Word const *> words;
    words.reserve(Stage0Data::words().size());
    for (auto const & word : Stage0Data::words())
        words.push_back(&word);
    std::sort(words.begin(), words.end(),
              [](auto const * l, auto const * r) { return mm_word_less(l->spelling, r->spelling); });
    std::vector<std::string> terms;
    terms.reserve(words.size());
    for (auto const * word : words)
        terms.push_back(word->spelling);
    std::vector<size_t> const starts = leaf_cuts::starts(terms, leaf_cuts::rule(Stage0Data::leaf_budget()));

    task.set_progress(0);
    task.set_goal(starts.size());

    // one header per leaf, and the leaf list for generate_code.py: "<name> <first word>" per leaf
    std::ofstream leaves_file{Stage0Data::leaves_filename(), std::ios::binary};
    std::set<std::string> names;
    for (size_t l = 0; l < starts.size(); ++l)
    {
        ++task.as_mutable_progress();
        size_t const end = l + 1 < starts.size() ? starts[l + 1] : words.size();
        std::string const name = leaf_cuts::name(terms[starts[l]]);
        if (!names.insert(name).second)
        {
            std::cout << "two leaves are named " << name << ", the second starting at '" << terms[starts[l]]
                      << "'" << std::endl;
            abort();
        }

        matchable::MatchableMaker mm;
        mm.includes.push_back("matchmaker/word_order.h");
        matchable::Matchable * m = mm.grab("word_" + name);
        m->add_property("int8_t", "pos");
        m->add_property("int", "ordinal_summation");
        for (auto const & attribute : Stage0Data::saved_attributes())
            m->add_property("int8_t", "is_" + attribute.as_string());
        m->sortkey = "mm_word_key";
        for (size_t i = starts[l]; i < end; ++i)
            m->add_variant(variant_of(*words[i]));

        std::string const path = Stage0Data::output_dir() + "/" + name + "/" + name + ".h";
        std::filesystem::create_directories(std::filesystem::path(path).parent_path());
        auto sa_status = mm.save_as(
            path,
            {matchable::save__content::matchables::grab()},
            matchable::save__grow_mode::wrap::grab()
        );
        if (sa_status != matchable::save__status::success::grab())
        {
            std::cout << "failed to save leaf: '" << name << "'\n"
                      << "           to file: '" << path << "'\n"
                      << " with save__status: '" << sa_status << "'" << std::endl;
            abort();
        }
        leaves_file << name << ' ' << terms[starts[l]] << '\n';
        SerialTask::check_progress(task);
    }
    if (!leaves_file)
    {
        std::cout << "failed to write: '" << Stage0Data::leaves_filename() << "'" << std::endl;
        abort();
    }
}
