#include <import_fallows.h>

#include <algorithm>
#include <cstddef>
#include <vector>

#include <matchmaker/word_order.h>



namespace
{
    // the term in lower case, or nothing for a term with a byte that is no letter and no hyphen
    std::string plain(std::string const & term)
    {
        for (char const c : term)
            if (!(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z') && c != '-')
                return "";
        return mm_word_key(term);
    }
}



bool import_fallows(
    Import::Type,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
)
{
    int key{-1};
    size_t at{0};
    while (at < input.size())
    {
        if (input.compare(at, 5, "KEY: ") == 0)
        {
            at += 5;
            size_t const end = std::min(input.find_first_of(" _.\r\n", at), input.size());
            key = contributions.add(plain(input.substr(at, end - at)));
            at = end;
        }
        else if (
            key >= 0 && (input.compare(at, 5, "SYN: ") == 0 || input.compare(at, 5, "ANT: ") == 0)
        )
        {
            std::vector<int> & list = input[at] == 'S' ? contributions[key].syn : contributions[key].ant;
            std::vector<int> words;
            for (at += 5; ; ++at)
            {
                size_t const end = input.find_first_of(" .,\r\n", at);
                if (end == std::string::npos)
                {
                    error = "the file ends before a period ends the list under '" +
                            contributions[key].spelling + "'";
                    return false;
                }
                int const word = contributions.add(plain(input.substr(at, end - at)));
                if (word >= 0)
                    words.push_back(word);
                at = end;
                if (input[at] == '.')
                    break;
            }
            dataset::add_links(list, words);
        }

        at = std::min(input.find_first_of("\r\n", at), input.size());
        while (at < input.size() && (input[at] == '\r' || input[at] == '\n'))
            ++at;
    }
    return true;
}
