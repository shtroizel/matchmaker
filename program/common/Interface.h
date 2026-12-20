#pragma once

#include "matchable/matchable.h"



// the program's interfaces, each reachable from another when it can run this time; running one gives
// the next, nil to quit. reachable is an int: matchable keeps values in a std::vector, and a bool
// property doesn't compile
PROPERTYx1_MATCHABLE(int, reachable, Interface, Shell, TerminalWindows, Window)
