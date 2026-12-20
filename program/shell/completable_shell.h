#pragma once

#include <string>
#include <vector>

#include "Interface.h"

/**
 * completable_shell() implements a simple, non-ncurses command-line app using the matchmaker library
 *
 * Given commands, it runs them in order and returns instead of reading stdin. :curses and :window
 * go to the interface they name when it is reachable. Returns the interface to go to, nil to quit.
 */
Interface::Type completable_shell(std::vector<std::string> const & commands, bool show_timing);
