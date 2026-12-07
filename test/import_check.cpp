// import_check <data dir> <parent prefix file> <datasets dir> <work dir>
// Compares the datasets the importers wrote from a data directory with what the stage 0 reader keeps from
// the same files: source by source, the same words with the same parts of speech and flags, once the
// datasets' words outside printable ASCII are set aside, which the reader skips. Each dataset must also
// load and save back byte for byte, in its text and through a header, and through the loader of datasets
// with the attributes its import states, and each of its synonyms and antonyms must be one of its words.
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <matchable/matchable.h>
#include <matchable/MatchableMaker.h>

#include <matchmaker/data_reader_common.h>
#include <matchmaker/parts_of_speech.h>

#include <dataset.h>
#include <Import.h>
#include <import_crumbs_hints.h>
#include <import_fallows.h>
#include <import_moby_part_of_speech.h>
#include <import_moby_thesaurus.h>
#include <import_word_list.h>
#include <SerialTask.h>
#include <Stage0Data.h>



namespace
{
    struct Values
    {
        std::string pos;
        std::set<std::string> flags;

        bool operator==(Values const & other) const { return pos == other.pos && flags == other.flags; }
    };

    using Words = std::map<std::string, Values>;


    std::string shown(Values const & values)
    {
        std::string text = "pos " + values.pos;
        for (auto const & flag : values.flags)
            text += " " + flag;
        return text;
    }


    // adds a variant's parts of speech, one 0 or 1 each, and its is_ flags to the word's values
    void merge(Words & words, matchable::MatchableVariant const & variant)
    {
        Values & values = words[matchable::escapable::unescape_all(variant.variant_name)];
        values.pos.resize(parts_of_speech::variants_by_string().size(), '0');
        for (auto const & [name, value, vect] : variant.properties)
        {
            if (name == "pos")
            {
                for (size_t i = 0; i < vect.size() && i < values.pos.size(); ++i)
                    if (vect[i] == "1")
                        values.pos[i] = '1';
            }
            else if (name.rfind("is_", 0) == 0 && value == "1")
            {
                values.flags.insert(name);
            }
        }
    }


    void run(SerialTask::Type task)
    {
        int const magic_number = 58;
        task.set_progress_steps(magic_number - task.as_string().length());
        task.as_run()(task);
    }


    Words kept_by_reader(std::vector<SerialTask::Type> const & tasks)
    {
        // the reader's progress output goes to stderr
        auto * const out = std::cout.rdbuf(std::cerr.rdbuf());
        SerialTask::reset_progress();
        run(SerialTask::preparing_spc_prefixes::grab());
        for (auto const & task : Stage0Data::reading_order())
            if (std::find(tasks.begin(), tasks.end(), task) != tasks.end())
                run(task);
        std::cout.rdbuf(out);

        Words words;
        Stage0Data::foreach_prefix(
            [&words](Prefix & p)
            {
                for (auto const & [name, m] : p.as_maker().matchables)
                    for (auto const & variant : m->variants())
                        merge(words, variant);
            }
        );
        return words;
    }


    bool held_by_dataset(std::filesystem::path const & path, Words & words)
    {
        matchable::MatchableMaker maker;
        matchable::load__status::Type const loaded = maker.load(path.string());
        if (loaded != matchable::load__status::success::grab())
        {
            std::cout << "FAIL: loading " << path << ": " << loaded << std::endl;
            return false;
        }
        if (maker.matchables.size() != 1 || maker.matchables.count("contributions") == 0)
        {
            std::cout << "FAIL: " << path << " holds other matchables than contributions" << std::endl;
            return false;
        }
        for (auto const & variant : maker.matchables.at("contributions")->variants())
            merge(words, variant);
        return true;
    }


    std::string slurp(std::filesystem::path const & path)
    {
        std::ifstream f{path, std::ios::binary};
        std::stringstream s;
        s << f.rdbuf();
        return s.str();
    }


    bool saves_back(std::filesystem::path const & path, std::filesystem::path const & again)
    {
        matchable::MatchableMaker maker;
        if (maker.load(path.string()) != matchable::load__status::success::grab() ||
                maker.save_as_text(again.string()) != matchable::save__status::success::grab())
        {
            std::cout << "FAIL: loading and saving " << path << std::endl;
            return false;
        }
        std::string const first = slurp(path);
        if (first.empty() || first != slurp(again))
        {
            std::cout << "FAIL: " << path << " differs when loaded and saved as " << again << std::endl;
            return false;
        }
        return true;
    }


    // whether the loader of datasets gives the import's attributes and contributions that save as the file
    bool loads_back(
        Import::Type import,
        std::filesystem::path const & path,
        std::filesystem::path const & again
    )
    {
        dataset::Contributions contributions;
        std::vector<std::pair<std::string, std::string>> attributes;
        std::string error;
        if (!contributions.load(path.string(), attributes, error))
        {
            std::cout << "FAIL: " << path << ": " << error << std::endl;
            return false;
        }
        std::string const first = slurp(path);
        if (attributes != dataset_attributes(import) || !contributions.save(again.string(), attributes) ||
                first.empty() || first != slurp(again))
        {
            std::cout << "FAIL: " << path << " differs when the loader of datasets read it and it was saved"
                      << " as " << again << std::endl;
            return false;
        }
        return true;
    }


    // whether the dataset saves as a header that loads and saves back as the dataset
    bool saves_through_header(std::filesystem::path const & path, std::filesystem::path const & header)
    {
        std::filesystem::path const again = header.string() + "_as_text";
        matchable::MatchableMaker from_text;
        matchable::MatchableMaker from_header;
        if (from_text.load(path.string()) != matchable::load__status::success::grab() ||
                from_text.save_as(header.string(), {matchable::save__content::matchables::grab()},
                                  matchable::save__grow_mode::wrap::grab()) !=
                    matchable::save__status::success::grab() ||
                from_header.load(header.string()) != matchable::load__status::success::grab() ||
                from_header.save_as_text(again.string()) != matchable::save__status::success::grab())
        {
            std::cout << "FAIL: saving " << path << " as " << header << " and that as " << again
                      << std::endl;
            return false;
        }
        std::string const first = slurp(path);
        if (first.empty() || first != slurp(again))
        {
            std::cout << "FAIL: " << path << " differs when saved as " << header << " and that as " << again
                      << std::endl;
            return false;
        }
        return true;
    }


    // whether each synonym and antonym in the dataset is a word the dataset declares
    bool declares_its_links(std::filesystem::path const & path)
    {
        matchable::MatchableMaker maker;
        if (maker.load(path.string()) != matchable::load__status::success::grab() ||
                maker.matchables.count("contributions") == 0)
        {
            std::cout << "FAIL: loading " << path << std::endl;
            return false;
        }
        matchable::Matchable * const contributions = maker.matchables.at("contributions");
        size_t undeclared{0};
        for (auto const & variant : contributions->variants())
        {
            for (auto const & [property, value, values] : variant.properties)
            {
                if (property != "syn" && property != "ant")
                    continue;
                for (auto const & link : values)
                {
                    if (contributions->has_variant(link))
                        continue;
                    if (++undeclared <= 5)
                        std::cout << "FAIL: " << path.filename().string() << ": '"
                                  << matchable::escapable::unescape_all(variant.variant_name)
                                  << "' links '" << matchable::escapable::unescape_all(link)
                                  << "', which the dataset doesn't declare" << std::endl;
                }
            }
        }
        return undeclared == 0;
    }


    struct Pairing
    {
        std::vector<SerialTask::Type> tasks;
        std::vector<Import::Type> imports;
    };
}



int main(int argc, char ** argv)
{
    if (argc != 5)
    {
        std::cout << "usage: import_check <data dir> <parent prefix file> <datasets dir> <work dir>"
                  << std::endl;
        return 2;
    }
    std::filesystem::path const datasets{argv[3]};
    std::filesystem::path const work{argv[4]};
    std::filesystem::remove_all(work);
    std::filesystem::create_directories(work / "book_vocabulary");
    std::filesystem::create_directories(work / "out");

    Stage0Data::data_dir() = argv[1];
    Stage0Data::parents_filename() = argv[2];
    Stage0Data::book_vocab_dir() = (work / "book_vocabulary").string();
    Stage0Data::output_dir() = (work / "out").string();
    Stage0Data::leaves_filename() = (work / "leaf_list").string();
    Stage0Data::dictionary_mode() = dictionary_usage::all::grab();
    select_books("all");

    std::vector<Pairing> const pairings{
        {{SerialTask::reading_spc_3201_spc__parl_SINGLE_parr_::grab()},
         {Import::moby_mns_word_mns_single::grab()}},
        {{SerialTask::reading_spc_3201_spc__parl_COMPOUND_parr_::grab()},
         {Import::moby_mns_word_mns_compound::grab()}},
        {{SerialTask::reading_spc_3201_spc__parl_COMMON_parr_::grab()},
         {Import::moby_mns_word_mns_common::grab()}},
        {{SerialTask::reading_spc_3201_spc__parl_NAMES_parr_::grab()},
         {Import::moby_mns_word_mns_names::grab()}},
        {{SerialTask::reading_spc_3201_spc__parl_NAMES_mns_F_parr_::grab()},
         {Import::moby_mns_word_mns_female_mns_names::grab()}},
        {{SerialTask::reading_spc_3201_spc__parl_NAMES_mns_M_parr_::grab()},
         {Import::moby_mns_word_mns_male_mns_names::grab()}},
        {{SerialTask::reading_spc_3201_spc__parl_PLACES_parr_::grab()},
         {Import::moby_mns_word_mns_places::grab()}},
        {{SerialTask::reading_spc_3201_spc__parl_CROSSWD_parr_::grab()},
         {Import::moby_mns_word_mns_crosswords::grab()}},
        {{SerialTask::reading_spc_3201_spc__parl_CRSWD_spc_D_parr_::grab()},
         {Import::moby_mns_word_mns_crosswords_mns_delta::grab()}},
        {{SerialTask::reading_spc_3201_spc__parl_ACRONYMS_parr_::grab()},
         {Import::moby_mns_word_mns_acronyms::grab()}},
        {{SerialTask::reading_spc_3202::grab()}, {Import::moby_mns_thesaurus::grab()}},
        {{SerialTask::reading_spc_3203::grab()}, {Import::moby_mns_part_mns_of_mns_speech::grab()}},
        {{SerialTask::reading_spc_Keys::grab()},
         {Import::crumbs_mns_hints::grab(), Import::crumbs_mns_hint_mns_definitions::grab()}},
    };

    int failures{0};
    for (auto const & pairing : pairings)
    {
        std::string names;
        Words held;
        bool loaded{true};
        for (auto const & import : pairing.imports)
        {
            names += (names.empty() ? "" : " and ") + import.as_string();
            loaded = held_by_dataset(datasets / import.as_string(), held) && loaded;
        }
        size_t const in_datasets = held.size();
        for (auto word = held.begin(); word != held.end();)
            word = dataset::printable(word->first) ? std::next(word) : held.erase(word);
        Words const kept = kept_by_reader(pairing.tasks);

        size_t differences{0};
        auto const differ =
            [&](std::string const & word, std::string const & how)
            {
                if (++differences <= 5)
                    std::cout << "FAIL: " << names << ": '" << word << "' " << how << std::endl;
            };
        for (auto const & [word, values] : kept)
        {
            auto const found = held.find(word);
            if (found == held.end())
                differ(word, "is kept by the stage 0 reader only");
            else if (!(found->second == values))
                differ(word, "is " + shown(found->second) + ", for the stage 0 reader " + shown(values));
        }
        for (auto const & [word, values] : held)
            if (kept.count(word) == 0)
                differ(word, "is in the dataset only");

        if (!loaded || differences != 0 || kept.empty())
            ++failures;
        std::cout << names << ": " << held.size() << " words and " << in_datasets - held.size()
                  << " outside ASCII, the stage 0 reader keeps " << kept.size() << ", " << differences
                  << " differences" << std::endl;
    }

    size_t saved_back{0};
    size_t loaded_back{0};
    size_t through_header{0};
    size_t links_declared{0};
    for (auto const & import : Import::variants_by_index())
    {
        std::string const name = import.as_string();
        if (saves_back(datasets / name, work / name))
            ++saved_back;
        else
            ++failures;
        if (loads_back(import, datasets / name, work / (name + "_loaded")))
            ++loaded_back;
        else
            ++failures;
        if (saves_through_header(datasets / name, work / (name + ".h")))
            ++through_header;
        else
            ++failures;
        if (declares_its_links(datasets / name))
            ++links_declared;
        else
            ++failures;
    }
    std::cout << saved_back << " of " << Import::variants_by_index().size()
              << " datasets load and save back byte for byte" << std::endl;
    std::cout << loaded_back << " of " << Import::variants_by_index().size()
              << " datasets come back from the loader of datasets and save as they were" << std::endl;
    std::cout << through_header << " of " << Import::variants_by_index().size()
              << " datasets save as a header that saves back as the dataset" << std::endl;
    std::cout << links_declared << " of " << Import::variants_by_index().size()
              << " datasets declare every word they link" << std::endl;

    std::cout << (failures == 0 ? "ok" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
