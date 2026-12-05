#include <import_moby_part_of_speech.h>

#include <cstddef>

#include <matchmaker/parts_of_speech.h>

#include <Lines.h>



bool import_moby_part_of_speech(
    Import::Type,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
)
{
    Lines lines{input};
    std::string line;
    size_t number{0};
    while (lines.next(line, number))
    {
        size_t const backslash = line.find('\\');
        if (backslash == std::string::npos)
        {
            error = "line " + std::to_string(number) + " has no backslash before its parts of speech";
            return false;
        }
        if (backslash == 0)
            continue;

        std::string const codes = line.substr(backslash + 1);
        if (!dataset::printable(codes))
        {
            error = "line " + std::to_string(number) + " has parts of speech outside printable ASCII";
            return false;
        }
        dataset::Word * const word = contributions.add(line.substr(0, backslash), number);
        if (nullptr == word)
            continue;

        for (char const code : codes)
        {
            auto const part = parts_of_speech::from_string(std::string(1, code == '!' ? 'n' : code));
            if (!part.is_nil())
                word->pos.set(part);
        }
    }
    return true;
}
