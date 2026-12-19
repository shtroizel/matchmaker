#pragma once

#include <matchable/matchable.h>



MATCHABLE(LibraryState, Loaded, Unloaded)

PROPERTYx1_MATCHABLE(LibraryState::Type, state, MatchmakerState, Instance)

MATCHABLE_VARIANT_PROPERTY_VALUE(MatchmakerState, Instance, state, LibraryState::Unloaded::grab())
