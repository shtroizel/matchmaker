#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <matchable/MatchableMaker.h>

#include <bake.h>
#include <dataset.h>
#include <Import.h>
#include <sha256.h>



namespace
{
    struct Baking
    {
        std::filesystem::path path;
        dataset::Collection collection;
        bool started{false};
        bool baked{false};
    };


    std::map<std::string, Baking> bakings;
    std::filesystem::path datasets_dir;


    bool stop(std::filesystem::path const & path, std::string const & why)
    {
        std::cout << path.string() << ": " << why << std::endl;
        return false;
    }


    // bakes the dataset of that name after its parent, when its parent is baked here too
    bool bake(std::string const & name)
    {
        Baking & baking = bakings.at(name);
        if (baking.baked)
            return true;
        dataset::Collection const & collection = baking.collection;
        if (baking.started)
            return stop(baking.path, "its parent '" + collection.parent + "' descends from it");
        baking.started = true;
        if (!collection.parent.empty() && bakings.count(collection.parent) != 0 && !bake(collection.parent))
            return false;

        dataset::Contributions baked = collection.contributions;
        if (!collection.parent.empty())
        {
            std::filesystem::path const parent_path = datasets_dir / collection.parent;
            if (!std::filesystem::is_regular_file(parent_path))
                return stop(baking.path, "its parent '" + collection.parent + "' is no dataset");
            std::string const sha256 = sha256::of_file(parent_path.string());
            if (sha256 != collection.parent_sha256)
                return stop(baking.path, "its parent '" + collection.parent + "' has the SHA-256 " +
                                         sha256 + ", not " + collection.parent_sha256);
            dataset::Contributions parent;
            std::vector<std::pair<std::string, std::string>> attributes;
            std::string error;
            if (!parent.load(parent_path.string(), attributes, error))
                return stop(parent_path, error);
            if (!dataset::bake(parent, collection, baked, error))
                return stop(baking.path, error);
        }

        std::filesystem::path const path = datasets_dir / name;
        if (!baked.save(path.string(), collection.attributes))
        {
            std::cout << "cannot write " << path.string() << std::endl;
            return false;
        }
        size_t synonyms{0};
        size_t antonyms{0};
        for (auto const & word : baked.words())
        {
            synonyms += word.syn.size();
            antonyms += word.ant.size();
        }
        std::cout << name << ": " << baked.words().size() << " words, " << synonyms << " synonyms, "
                  << antonyms << " antonyms" << std::endl;
        baking.baked = true;
        return true;
    }


    // Whether the basespec names no dataset beside a fork of it, whose corrections it would undo, up the
    // whole line of parents. A line that comes back to a fork is the bake's to refuse, so a walk up a line
    // takes no more steps than there are datasets to bake
    bool keeps_forks(std::filesystem::path const & basespec)
    {
        matchable::MatchableMaker maker;
        std::string reason;
        matchable::load__status::Type const status = maker.load(basespec.string(), reason);
        if (status == matchable::load__status::io_error::grab())
            return stop(basespec, "cannot be read");
        if (status == matchable::load__status::unsupported_version::grab())
            return stop(basespec, "is matchable text of a version this bake doesn't know");
        if (status != matchable::load__status::success::grab())
            return stop(basespec, "has a syntax error: " + reason);
        if (maker.matchables.count("basespec") == 0)
            return stop(basespec, "holds no matchable named basespec");

        std::vector<std::string> listed;
        for (auto const & variant : maker.matchables.at("basespec")->variants())
            listed.push_back(matchable::escapable::unescape_all(variant.variant_name));
        for (auto const & name : listed)
        {
            auto found = bakings.find(name);
            for (size_t step = 0; found != bakings.end() && step < bakings.size(); ++step)
            {
                std::string const & parent = found->second.collection.parent;
                if (std::find(listed.begin(), listed.end(), parent) != listed.end())
                    return stop(basespec, "'" + parent + "' is listed beside '" + name +
                                      "', which descends from it");
                found = bakings.find(parent);
            }
        }
        return true;
    }
}



int main(int argc, char ** argv)
{
    if (argc != 3 && argc != 4)
    {
        std::cout << "program expects 2 or 3 arguments:\n"
                  << "    [1]  data directory, holding the datasets written by hand, each a file of its\n"
                  << "         name\n"
                  << "    [2]  datasets directory, holding what the importers wrote, where each dataset\n"
                  << "         of the data directory is baked into a file of its name, a fork after its\n"
                  << "         parent\n"
                  << "    [3]  basespec (optional): the bake stops at a basespec that names a dataset\n"
                  << "         beside a fork of it"
                  << std::endl;
        return 2;
    }
    std::filesystem::path const data_dir{argv[1]};
    datasets_dir = argv[2];

    std::vector<std::filesystem::path> files;
    for (auto const & entry : std::filesystem::directory_iterator(data_dir))
        if (entry.is_regular_file())
            files.push_back(entry.path());
    std::sort(files.begin(), files.end());
    for (auto const & path : files)
    {
        std::string const name = path.filename().string();
        if (!Import::from_string(name).is_nil())
        {
            stop(path, "an importer writes the dataset '" + name + "' too");
            return 1;
        }
        Baking & baking = bakings[name];
        baking.path = path;
        std::string error;
        if (!baking.collection.load(path.string(), error))
        {
            stop(path, error);
            return 1;
        }
    }

    if (argc == 4 && !keeps_forks(argv[3]))
        return 1;

    std::filesystem::create_directories(datasets_dir);
    for (auto const & named : bakings)
        if (!bake(named.first))
            return 1;
    return 0;
}
