#pragma once

#include "SerialTask.h"


bool write_relations(SerialTask::Type);


MATCHABLE_VARIANT_PROPERTY_VALUE(SerialTask, writing_spc_relations, run, &write_relations)
