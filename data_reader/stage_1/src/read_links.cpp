#include "read_links.h"

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#ifdef Q_ONLY
    #include <matchmaker_q/matchmaker.h>
#else
    #include <matchmaker/matchmaker.h>
#endif

#include <dataset.h>

#include "Stage1Data.h"



namespace
{
    // the build's choice until each link says which dataset it is from
    std::string const walled_dataset{"crumbs-hints"};



    dataset::Contributions loaded(std::filesystem::path const & path)
    {
        dataset::Contributions contributions;
        std::vector<std::pair<std::string, std::string>> attributes;
        std::string error;
        if (!contributions.load(path.string(), attributes, error))
        {
            std::cout << "\n" << path.string() << ": " << error << std::endl;
            std::exit(1);
        }
        return contributions;
    }



    // the alphabetic index of the word a spelling means, -1 for no word
    int meant_by(std::string const & spelling)
    {
        bool found{false};
        int const index = mm_lookup(spelling.c_str(), &found);
        if (found)
            return index;
        int start{0};
        int length{0};
        mm_lookup_any_case(spelling.c_str(), &start, &length);
        return length == 1 ? start : -1;
    }



    void link_words(
        std::string const & name,
        dataset::Contributions const & contributions,
        SerialTask::Type task
    )
    {
        auto const & words = contributions.words();
        std::vector<int> meant;
        meant.reserve(words.size());
        for (auto const & word : words)
            meant.push_back(meant_by(word.spelling));

        bool const walled = name == walled_dataset;
        std::vector<bool> & behind_wall = Stage1Data::nil.as_mutable_walled();
        if (walled)
            for (int const index : meant)
                if (index >= 0)
                    behind_wall[index] = true;

        auto const stands = [&](int index) { return index >= 0 && (walled || !behind_wall[index]); };
        auto const add =
            [&](std::vector<int> & list, std::vector<int> const & positions)
            {
                std::vector<int> standing;
                for (int const position : positions)
                    if (stands(meant[position]))
                        standing.push_back(meant[position]);
                dataset::add_links(list, standing);
            };

        for (size_t position = 0; position < words.size(); ++position)
        {
            int const index = meant[position];
            if (stands(index))
            {
                add(Stage1Data::nil.as_mutable_synonyms()[index], words[position].syn);
                add(Stage1Data::nil.as_mutable_antonyms()[index], words[position].ant);
            }
            ++task.as_mutable_progress();
            SerialTask::check_progress(task);
        }
    }
}



bool read_links(SerialTask::Type task)
{
    std::vector<dataset::Contributions> datasets;
    size_t words{0};
    for (auto const & name : task.as_datasets_vect())
    {
        datasets.push_back(loaded(std::filesystem::path{Stage1Data::nil.as_datasets_dir()} / name));
        words += datasets.back().words().size();
    }
    task.set_goal(words);
    task.set_progress(0);
    for (size_t i = 0; i < datasets.size(); ++i)
        link_words(task.as_datasets_vect()[i], datasets[i], task);
    return true;
}
