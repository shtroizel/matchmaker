// import_check <datasets dir> <work dir>
// Checks each dataset the importers wrote: it loads and saves back byte for byte, in its text and through
// a header, and through the loader of datasets with the attributes its import states, and each of its
// synonyms and antonyms is one of its words.
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <matchable/matchable.h>
#include <matchable/MatchableMaker.h>

#include <dataset.h>
#include <Import.h>
#include <import_crumbs_hints.h>
#include <import_fallows.h>
#include <import_moby_part_of_speech.h>
#include <import_moby_thesaurus.h>
#include <import_word_list.h>



namespace
{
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
        std::string reason;
        if (maker.load(path.string(), reason) != matchable::load__status::success::grab() ||
                maker.save_as_text(again.string()) != matchable::save__status::success::grab())
        {
            std::cout << "FAIL: loading and saving " << path << (reason.empty() ? "" : ": " + reason)
                      << std::endl;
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
        std::string reason;
        if (from_text.load(path.string(), reason) != matchable::load__status::success::grab() ||
                from_text.save_as(header.string(), {matchable::save__content::matchables::grab()},
                                  matchable::save__grow_mode::wrap::grab()) !=
                    matchable::save__status::success::grab() ||
                from_header.load(header.string(), reason) != matchable::load__status::success::grab() ||
                from_header.save_as_text(again.string()) != matchable::save__status::success::grab())
        {
            std::cout << "FAIL: saving " << path << " as " << header << " and that as " << again
                      << (reason.empty() ? "" : ": " + reason) << std::endl;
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
        std::string reason;
        if (maker.load(path.string(), reason) != matchable::load__status::success::grab() ||
                maker.matchables.count("contributions") == 0)
        {
            std::cout << "FAIL: loading " << path << (reason.empty() ? "" : ": " + reason) << std::endl;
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
}



int main(int argc, char ** argv)
{
    if (argc != 3)
    {
        std::cout << "usage: import_check <datasets dir> <work dir>" << std::endl;
        return 2;
    }
    std::filesystem::path const datasets{argv[1]};
    std::filesystem::path const work{argv[2]};
    std::filesystem::remove_all(work);
    std::filesystem::create_directories(work);

    int failures{0};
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
