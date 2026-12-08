#pragma once

#include <filesystem>

#include <SerialTask.h>



// adds each word of the task's datasets, which are files of the datasets directory, with its parts of
// speech and flags; a word with a byte outside printable ASCII is passed over
bool read_datasets(SerialTask::Type task);

// the same for the dataset in one file. A dataset that doesn't load stops the reader with the reason
void read_dataset(std::filesystem::path const & path, SerialTask::Type task);

#define READS(task, ...)                                                                                   \
    MATCHABLE_VARIANT_PROPERTY_VALUE(SerialTask, task, run, &read_datasets)                                \
    MATCHABLE_VARIANT_PROPERTY_VALUES(SerialTask, task, datasets, __VA_ARGS__)

READS(reading_spc_hints, "crumbs-hints", "crumbs-hint-definitions")
READS(reading_spc_3201_spc__parl_SINGLE_parr_, "moby-word-single")
READS(reading_spc_3201_spc__parl_COMPOUND_parr_, "moby-word-compound")
READS(reading_spc_3201_spc__parl_COMMON_parr_, "moby-word-common")
READS(reading_spc_3201_spc__parl_NAMES_parr_, "moby-word-names")
READS(reading_spc_3201_spc__parl_NAMES_mns_F_parr_, "moby-word-female-names")
READS(reading_spc_3201_spc__parl_NAMES_mns_M_parr_, "moby-word-male-names")
READS(reading_spc_3201_spc__parl_PLACES_parr_, "moby-word-places")
READS(reading_spc_3201_spc__parl_CROSSWD_parr_, "moby-word-crosswords")
READS(reading_spc_3201_spc__parl_CRSWD_spc_D_parr_, "moby-word-crosswords-delta")
READS(reading_spc_3201_spc__parl_ACRONYMS_parr_, "moby-word-acronyms")
READS(reading_spc_3202, "moby-thesaurus")
READS(reading_spc_3203, "moby-part-of-speech")

#undef READS
