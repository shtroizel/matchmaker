#include <import_crumbs_keys.h>

#include <cstddef>
#include <functional>

#include <Lines.h>



namespace
{
    MATCHABLE(Mode, Term, Syn, Ant, Def)

    std::string const mode_mark{"~][~"};
    std::string const space_line{"_spc_"};


    // calls each with every line that stands under a mode line, with that mode and the line's number
    bool read(
        std::string const & input,
        std::function<void (Mode::Type, std::string const &, size_t)> const & each,
        std::string & error
    )
    {
        Lines lines{input};
        std::string line;
        size_t number{0};
        Mode::Type mode;
        while (lines.next(line, number))
        {
            if (line.compare(0, mode_mark.size(), mode_mark) == 0)
            {
                mode = Mode::from_string(line.substr(mode_mark.size()));
                if (mode.is_nil())
                {
                    error = "line " + std::to_string(number) + " names a mode that is not one of:";
                    for (auto const & m : Mode::variants_by_index())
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



bool import_crumbs_keys(
    Import::Type,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
)
{
    dataset::Word * term{nullptr};
    return read(
        input,
        [&](Mode::Type mode, std::string const & line, size_t number)
        {
            if (mode == Mode::Def::grab())
                return;

            dataset::Word * const word = contributions.add(line == space_line ? " " : line, number);
            if (mode == Mode::Term::grab())
                term = word;
            else if (nullptr != term && nullptr != word)
                dataset::add_links(mode == Mode::Syn::grab() ? term->syn : term->ant, {word->spelling});
        },
        error
    );
}



bool import_crumbs_key_definitions(
    Import::Type,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
)
{
    return read(
        input,
        [&](Mode::Type mode, std::string const & line, size_t number)
        {
            if (mode == Mode::Def::grab() && line != space_line)
                contributions.add(line, number);
        },
        error
    );
}
