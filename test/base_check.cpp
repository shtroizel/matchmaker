// base_check <base file> <datasets dir>
// Reads a base as the data reader does and prints its name and its entries in listed order: what each
// names, a book or a dataset, and each mark it has. A file that is no base is refused with its path and
// the reason, and the exit status 1.
#include <iostream>
#include <string>
#include <vector>

#include <base.h>



int main(int argc, char ** argv)
{
    if (argc != 3)
    {
        std::cerr << "usage: " << argv[0] << " <base file> <datasets dir>" << std::endl;
        return 2;
    }

    std::string name;
    std::vector<base::Entry> entries;
    std::string error;
    if (!base::load(argv[1], argv[2], name, entries, error))
    {
        std::cout << argv[1] << ": " << error << std::endl;
        return 1;
    }

    std::cout << "base " << name << ": " << entries.size() << " entries\n";
    for (auto const & entry : entries)
    {
        std::cout << entry.name << ":";
        if (!entry.book.is_nil())
            std::cout << " book " << entry.book;
        else
            std::cout << " dataset";
        std::cout << (entry.annotate_only ? " annotate_only" : "") << (entry.wall ? " wall" : "") << "\n";
    }
    return 0;
}
