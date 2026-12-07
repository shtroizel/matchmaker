#include "fill_reflections.h"

#include <algorithm>
#include <cstring>
#include <numeric>
#include <vector>

#ifdef Q_ONLY
    #include <matchmaker_q/matchmaker.h>
#else
    #include <matchmaker/matchmaker.h>
#endif

#include "Stage1Data.h"



// if you belong to me then I belong to you...
static void reflect(IndexTable & links, int term)
{
    for (int const other : links[term])
    {
        std::vector<int> & back = links[other];
        if (std::find(back.begin(), back.end(), term) == back.end())
            back.push_back(term);
    }
}



bool fill_reflections(SerialTask::Type task)
{
    task.set_goal(mm_count());
    task.set_progress(0);
    task.set_printed_progress(0);

    // the terms take their turns in the order of their spellings' bytes, and a term's reflected links
    // follow its own in the order of the turns that add them
    std::vector<char const *> spellings;
    spellings.reserve(mm_count());
    for (int term = 0; term < mm_count(); ++term)
        spellings.push_back(mm_at(term, nullptr));
    std::vector<int> turns(mm_count());
    std::iota(turns.begin(), turns.end(), 0);
    std::sort(
        turns.begin(), turns.end(),
        [&](int l, int r) { return std::strcmp(spellings[l], spellings[r]) < 0; }
    );

    for (int const term : turns)
    {
        reflect(Stage1Data::nil.as_mutable_synonyms(), term);
        reflect(Stage1Data::nil.as_mutable_antonyms(), term);

        ++task.as_mutable_progress();
        SerialTask::check_progress(task);
    }

    return true;
}
