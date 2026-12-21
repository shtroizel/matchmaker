#pragma once

#include "matchable/matchable.h"



// the program's interfaces, named for what each offers: Words is drawn in the terminal and Books in the
// window, for now. Each is reachable from another when it can run this time; running one gives the next,
// nil to quit
PROPERTYx1_MATCHABLE(bool, reachable, Interface, Shell, Words, Books)
