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
// sources for their words, in Stage0Data::reading_order(); the tasks after it work on every word by its
// alphabetic index (terms.h)
// datasets: the datasets a task reads or takes links from, by name
PROPERTYx6_MATCHABLE(
    run_func, run,
    unsigned long, progress,
    unsigned long, goal,
    int, progress_steps,
    int, printed_progress,
    std::string, datasets,

    SerialTask,

    reading_spc_Crumbs,
    reading_spc_hints,
    reading_spc_3201_spc__parl_SINGLE_parr_,
    reading_spc_3201_spc__parl_COMPOUND_parr_,
    reading_spc_3201_spc__parl_COMMON_parr_,
    reading_spc_3201_spc__parl_NAMES_parr_,
    reading_spc_3201_spc__parl_NAMES_mns_F_parr_,
    reading_spc_3201_spc__parl_NAMES_mns_M_parr_,
    reading_spc_3201_spc__parl_PLACES_parr_,
    reading_spc_3201_spc__parl_CROSSWD_parr_,
    reading_spc_3201_spc__parl_CRSWD_spc_D_parr_,
    reading_spc_3201_spc__parl_ACRONYMS_parr_,
    reading_spc_3202,
    reading_spc_3203,
    saving_spc_matchables,
    discover_spc_book_spc_vocabulary,
    linking_spc_hints,
    linking_spc_51155,
    linking_spc_3202,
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
    void check_progress(SerialTask::Type task);
    Buch::Type book_of(SerialTask::Type task);
}
