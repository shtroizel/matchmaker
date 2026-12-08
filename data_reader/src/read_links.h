#pragma once

#include "SerialTask.h"



// adds the links of the task's datasets, which are files of the datasets directory, word by word in each
// dataset's order. A word of a dataset means its exact spelling when the dictionary has it, otherwise its
// only case form; one with several case forms and none exact means no word, and a link from or to no word
// is passed over. The words of the walled dataset take links from it alone: a link of another dataset
// from or to one of them is passed over, so the walled dataset is linked first. A dataset that doesn't
// load stops the reader with the reason
bool read_links(SerialTask::Type task);

#define LINKS(task, ...)                                                                                   \
    MATCHABLE_VARIANT_PROPERTY_VALUE(SerialTask, task, run, &read_links)                                   \
    MATCHABLE_VARIANT_PROPERTY_VALUES(SerialTask, task, datasets, __VA_ARGS__)

LINKS(linking_spc_hints, "crumbs-hints")
LINKS(linking_spc_51155, "fallows")
LINKS(linking_spc_3202, "moby-thesaurus")

#undef LINKS
