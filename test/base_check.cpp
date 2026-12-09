// base_check <base file> <data dir> <datasets dir>
// Reads a base as the data reader does and prints its name and its entries in listed order: for a book
// "book", for a dataset the directory its file is in, and each mark it has. A file that is no base is
// refused with its path and the reason, and the exit status 1.
#include <iostream>
#include <string>
#include <vector>

#include <base.h>



int main(int argc, char ** argv)
{
    if (argc != 4)
    {
        std::cerr << "usage: " << argv[0] << " <base file> <data dir> <datasets dir>" << std::endl;
        return 2;
    }

    std::string const data_dir{argv[2]};
    std::string name;
    std::vector<base::Entry> entries;
    std::string error;
    if (!base::load(argv[1], data_dir, argv[3], name, entries, error))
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
        else if (entry.dataset.parent_path() == std::filesystem::path{data_dir})
            std::cout << " dataset of the data directory";
        else
            std::cout << " dataset";
        std::cout << (entry.annotate_only ? " annotate_only" : "") << (entry.wall ? " wall" : "") << "\n";
    }
    return 0;
}
