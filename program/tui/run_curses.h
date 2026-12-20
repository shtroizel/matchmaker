#pragma once

#include "Interface.h"



// runs the terminal windows until the user leaves them, and gives the interface to go to, nil to quit;
// they come back as they were left at the next run
Interface::Type run_curses(bool borders);

// ends the terminal windows for good, after their last run
void end_curses();
