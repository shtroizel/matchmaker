#include <iostream>
#include <string>

#include "bases.h"



// about_check <about>: prints what the reader of a slot's file about gives for the file: a line for each
// attribute, then a line for each dataset with a line for each of its values after it
// about_check <about> <base> <slot>: prints the lines of the about of a base of that name whose slot holds
// the file; the slot of a base not baked yet is empty
int main(int argc, char ** argv)
{
    if (argc != 2 && argc != 4)
    {
        std::cerr << "usage: about_check <about> [<base> <slot>]" << std::endl;
        return 2;
    }

    bases::About const about = bases::read_about(argv[1]);
    if (argc == 4)
    {
        for (std::string const & line : bases::about_lines({argv[2], argv[3], about}))
            std::cout << line << "\n";
        return 0;
    }

    for (auto const & attribute : about.attributes)
        std::cout << "attribute " << attribute.first << " " << attribute.second << "\n";
    for (bases::About::Dataset const & dataset : about.datasets)
    {
        std::cout << "dataset " << dataset.name << "\n";
        for (auto const & value : dataset.values)
            std::cout << "    " << value.first << " " << value.second << "\n";
    }
    return 0;
}
