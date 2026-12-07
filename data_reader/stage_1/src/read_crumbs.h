#pragma once

#include "SerialTask.h"



namespace crumbs_text
{
    bool read_crumbs(SerialTask::Type);
}

MATCHABLE_VARIANT_PROPERTY_VALUE(SerialTask, reading_spc_crumbs, run, &crumbs_text::read_crumbs)
