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
    Lines lines{input};
    std::string line;
    size_t number{0};
    while (lines.next(line, number))
    {
        dataset::Word * key{nullptr};
        std::vector<std::string> synonyms;
        for (size_t start = 0; start <= line.size();)
        {
            size_t const comma = std::min(line.find(',', start), line.size());
            std::string const field = line.substr(start, comma - start);
            dataset::Word * const word = contributions.add(field, number);
            if (start == 0)
                key = word;
            else if (nullptr != word)
                synonyms.push_back(field);
            start = comma + 1;
        }
        if (nullptr != key)
            dataset::add_links(key->syn, synonyms);
    }
    return true;
}
