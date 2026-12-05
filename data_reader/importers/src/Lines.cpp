#include <Lines.h>

#include <algorithm>



Lines::Lines(std::string const & text) : text{text}
{
}



bool Lines::next(std::string & line, size_t & number)
{
    while (position < text.size())
    {
        size_t const end = std::min(text.find_first_of("\r\n", position), text.size());
        line = text.substr(position, end - position);
        number = ++count;
        position = end;
        if (position < text.size())
            position += text.compare(position, 2, "\r\n") == 0 ? 2 : 1;
        if (!line.empty())
            return true;
    }
    return false;
}
