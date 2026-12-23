#pragma once

#include "SerialTask.h"



// The task linking: adds the links of the task's dataset, which reading kept with its entry of the basespec,
// word by word in the dataset's order. A word of a dataset means its exact spelling when the dictionary
// has it, otherwise its only case form; one with several case forms and none exact means no word, and a
// link from or to no word is passed over. The words of a walled dataset take links from walled datasets
// alone: a link of another dataset from or to one of them is passed over, wherever the basespec names it
bool link_dataset(SerialTask::Type task);

MATCHABLE_VARIANT_PROPERTY_VALUE(SerialTask, linking, run, &link_dataset)
