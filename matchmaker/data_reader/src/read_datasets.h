#pragma once

#include <SerialTask.h>



// The task reading: gives each word of the task's dataset, an entry of the basespec, its parts of speech and
// flags. A dataset the basespec marks annotate_only adds no word, and any other adds its words. A word with a
// byte outside printable ASCII is passed over. A dataset that has links, or that the basespec walls, is kept
// with its entry for linking. A dataset that doesn't load stops the reader with the reason
bool read_dataset(SerialTask::Type task);

MATCHABLE_VARIANT_PROPERTY_VALUE(SerialTask, reading, run, &read_dataset)
