#pragma once

#include "SerialTask.h"



bool write_ordinal_summations(SerialTask::Type);

MATCHABLE_VARIANT_PROPERTY_VALUE(
    SerialTask,
    writing_spc_ordinal_summations,
    run,
    &write_ordinal_summations
)
