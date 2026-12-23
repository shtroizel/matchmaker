#include "read_links.h"

#include <cstddef>
#include <string>
#include <vector>

#include <terms.h>

#include <basespec.h>
#include <dataset.h>

#include "ArrayData.h"



namespace
{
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



    std::vector<int> meant_by_words(dataset::Contributions const & contributions)
    {
        std::vector<int> meant;
        meant.reserve(contributions.words().size());
        for (auto const & word : contributions.words())
            meant.push_back(meant_by(word.spelling));
        return meant;
    }
}



bool link_dataset(SerialTask::Type task)
{
    // the wall stands before any link is added, so the basespec may name a walled dataset anywhere
    std::vector<bool> & behind_wall = ArrayData::nil.as_mutable_walled();
    for (auto const & entry : basespec::entries())
        if (entry.wall)
            for (int const index : meant_by_words(entry.kept))
                if (index >= 0)
                    behind_wall[index] = true;

    basespec::Entry const & entry = basespec::entry(task.as_dataset());
    auto const & words = entry.kept.words();
    std::vector<int> const meant = meant_by_words(entry.kept);
    task.set_goal(words.size());
    task.set_progress(0);

    auto const stands = [&](int index) { return index >= 0 && (entry.wall || !behind_wall[index]); };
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
            add(ArrayData::nil.as_mutable_synonyms()[index], words[position].syn);
            add(ArrayData::nil.as_mutable_antonyms()[index], words[position].ant);
        }
        ++task.as_mutable_progress();
        SerialTask::check_progress(task);
    }
    return true;
}
