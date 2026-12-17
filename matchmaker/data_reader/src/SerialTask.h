#pragma once

#ifdef MATCHABLE_OMIT_BY_INDEX
    matchable with by_index required for the data reader
#endif
#include <matchable/matchable_fwd.h>
#include <matchable/matchable.h>

#include <functional>
#include <string>

#include <matchmaker/data_reader_common.h>



MATCHABLE_FWD(SerialTask)
using run_func = std::function<bool (SerialTask::Type)>;

// The reader's tasks, in the order they are declared in. The tasks ahead of saving matchables read the
// base's entries for their words: a book's own tasks, and reading for each dataset. The tasks after it
// work on every word by its alphabetic index (terms.h), linking once for each dataset with links
// dataset: the dataset reading or linking works on, by its name in the base
PROPERTYx6_MATCHABLE(
    run_func, run,
    unsigned long, progress,
    unsigned long, goal,
    int, progress_steps,
    int, printed_progress,
    std::string, dataset,

    SerialTask,

    reading_spc_Crumbs,
    reading,
    saving_spc_matchables,
    discover_spc_book_spc_vocabulary,
    linking,
    fill_spc_reflections,
    calculating_spc_longest_spc_words,
    discover_spc_embedded_spc_words,
    generating_spc_ordinal_summation_dot_h,
    reading_spc_crumbs,
    creating_spc_books,
    recording_spc_word_spc_locations,
    writing_spc_relations
)


namespace SerialTask
{
    void reset_progress();
    // the task starts with no progress made or printed: reading and linking run once for each dataset
    void reset_progress(SerialTask::Type task);
    void check_progress(SerialTask::Type task);
    // prints what is left of the line of a task that ended well, up to its SUCCESS
    void finish_progress(SerialTask::Type task);
    Buch::Type book_of(SerialTask::Type task);
    // the task's name, followed by its dataset when it works on one
    std::string label(SerialTask::Type task);
}
