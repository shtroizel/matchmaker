#pragma once

#include <filesystem>



/*
    A fill makes a root's data, <root>/data, hold what an origin holds: a folder with data as a root keeps
    it, the sources as their archives and the basespecs in its folder basespecs. A file comes in where the
    root has none of its name or one with other bytes. A basespec comes in only where the root has none of
    its name, since a basespec in a root is the one its person keeps. Nothing the root holds is removed, and
    a name that begins with a dot stays behind, so another root's data, or a clone, can be an origin.
*/

namespace driver
{
    // fills the data of the root the program lies in from the origin, saying what it did on stdout, and
    // gives the exit status
    int fill(std::filesystem::path const & origin);
}
