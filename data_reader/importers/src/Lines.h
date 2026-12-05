#pragma once

#include <cstddef>
#include <string>



// the lines of a text, each ended by a CR, an LF or a CR LF, the last with or without one
class Lines
{
public:
    explicit Lines(std::string const & text);

    // the next line that has a byte, and its number counted from 1; false after the last
    bool next(std::string & line, size_t & number);

private:
    std::string const & text;
    size_t position{0};
    size_t count{0};
};
