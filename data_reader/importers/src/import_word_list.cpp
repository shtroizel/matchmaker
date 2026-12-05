#include <import_word_list.h>

#include <cstddef>

#include <Lines.h>



bool import_word_list(
    Import::Type import,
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
        dataset::Word * const word = contributions.add(line, number);
        if (nullptr == word)
            continue;

        bool const joined = line.find_first_of("- ") != std::string::npos;
        for (auto const & flag : import.as_flags_vect())
            if (flag != word_flag::compound::grab() || joined)
                word->flags.set(flag);
    }
    return true;
}
