#pragma once

#include <string>

#include <Import.h>



// each KEY: with the words of the SYN: and ANT: lists under it, a list running to its first period;
// all in lower case, and a key or a word with a byte that is no letter and no hyphen is dropped
bool import_fallows(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);
