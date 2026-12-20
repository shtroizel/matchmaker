#pragma once

#include "Interface.h"



// the window's completions hold the book's words, and it follows the library's state: call before a load
void prepare_window();

bool display_answers();

// runs the window until it is left or closed, and gives the interface to go to, nil to quit; the first
// run builds it on the command line Fl::args read, and it comes back as it was left at the next
Interface::Type run_window(int argc, char ** argv);

// leaves the window for an interface, when that interface is reachable
void leave_window(Interface::Type to);
