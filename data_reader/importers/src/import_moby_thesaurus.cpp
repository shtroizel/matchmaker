#include <import_moby_thesaurus.h>

#include <algorithm>
#include <cstddef>
#include <vector>

#include <Lines.h>



bool import_moby_thesaurus(
    Import::Type,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string &
)
{
    std::string line;
    size_t number{0};

    Lines key_lines{input};
    while (key_lines.next(line, number))
        contributions.add(line.substr(0, line.find(',')), number);

    Lines lines{input};
    while (lines.next(line, number))
    {
        int key{-1};
        std::vector<int> synonyms;
        for (size_t start = 0; start <= line.size();)
        {
            size_t const comma = std::min(line.find(',', start), line.size());
            int const word = contributions.add(line.substr(start, comma - start), number);
            if (start == 0)
                key = word;
            else if (word >= 0)
                synonyms.push_back(word);
            start = comma + 1;
        }
        if (key >= 0)
            dataset::add_links(contributions[key].syn, synonyms);
    }
    return true;
}
