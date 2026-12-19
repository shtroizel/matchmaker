#include "write_ordinal_summations.h"

#include <vector>

#include <terms.h>

#include "write_array.h"



// writes the terms of each ordinal summation, from 0 up to the largest a term has, as alphabetic indexes,
// ascending, in blocks of summations, and how many summations there are
bool write_ordinal_summations(SerialTask::Type task)
{
    std::vector<std::vector<int>> terms;
    for (int index = 0; index < mm_count(); ++index)
    {
        int const summation = mm_ordinal_summation(index);
        if (summation >= (int) terms.size())
            terms.resize(summation + 1);
        terms[summation].push_back(index);
    }

    task.set_progress(0);
    task.set_goal(terms.size());

    std::vector<int> summation_ints;
    summation_ints.reserve(terms.size());
    for (auto const & list : terms)
        summation_ints.push_back((int) list.size());
    return write_value("ordinal_summations_count", (int) terms.size()) &&
           write_term_blocks(
               "ordinal_summations", "ordinal_summations_shift", summation_ints,
               [&](int summation, std::vector<int> & block)
               {
                   block.insert(block.end(), terms[summation].begin(), terms[summation].end());
                   ++task.as_mutable_progress();
                   SerialTask::check_progress(task);
               }
           );
}
