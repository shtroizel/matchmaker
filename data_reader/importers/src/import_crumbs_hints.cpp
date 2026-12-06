#include <import_crumbs_hints.h>

#include <cstddef>
#include <functional>

#include <Lines.h>



// at file scope, since Clang reports each function of a matchable in an unnamed namespace that the file
// leaves uncalled
MATCHABLE(HintsMode, Term, Syn, Ant, Def)

namespace
{
    std::string const mode_mark{"~][~"};
    std::string const space_line{"_spc_"};


    // calls each with every line that stands under a mode line, with that mode and the line's number
    bool read(
        std::string const & input,
        std::function<void (HintsMode::Type, std::string const &, size_t)> const & each,
        std::string & error
    )
    {
        Lines lines{input};
        std::string line;
        size_t number{0};
        HintsMode::Type mode;
        while (lines.next(line, number))
        {
            if (line.compare(0, mode_mark.size(), mode_mark) == 0)
            {
                mode = HintsMode::from_string(line.substr(mode_mark.size()));
                if (mode.is_nil())
                {
                    error = "line " + std::to_string(number) + " names a mode that is not one of:";
                    for (auto const & m : HintsMode::variants_by_index())
                        error += " " + m.as_string();
                    return false;
                }
            }
            else if (mode.is_nil())
            {
                error = "line " + std::to_string(number) + " stands above the first mode line";
                return false;
            }
            else
            {
                each(mode, line, number);
            }
        }
        return true;
    }
}



bool import_crumbs_hints(
    Import::Type,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
)
{
    dataset::Word * term{nullptr};
    return read(
        input,
        [&](HintsMode::Type mode, std::string const & line, size_t number)
        {
            if (mode == HintsMode::Def::grab())
                return;

            dataset::Word * const word = contributions.add(line == space_line ? " " : line, number);
            if (mode == HintsMode::Term::grab())
                term = word;
            else if (nullptr != term && nullptr != word)
                dataset::add_links(
                    mode == HintsMode::Syn::grab() ? term->syn : term->ant, {word->spelling}
                );
        },
        error
    );
}



bool import_crumbs_hint_definitions(
    Import::Type,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
)
{
    return read(
        input,
        [&](HintsMode::Type mode, std::string const & line, size_t number)
        {
            if (mode == HintsMode::Def::grab() && line != space_line)
                contributions.add(line, number);
        },
        error
    );
}
