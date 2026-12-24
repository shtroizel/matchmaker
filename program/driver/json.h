#pragma once

#include <string>
#include <utility>
#include <vector>



namespace driver
{
    // a JSON value as it was read: a string's characters, or a number or a literal as written, in text; an
    // array's values in items; an object's in members, in the order read
    struct Json
    {
        std::string text;
        std::vector<Json> items;
        std::vector<std::pair<std::string, Json>> members;

        // the member of that name, or a value that holds nothing
        Json const & at(std::string const & name) const;
    };

    // reads the one JSON value a text holds, and says whether the text held one and nothing else
    bool read_json(std::string const & text, Json & value);
}
