#include "files.h"

#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <system_error>
#include <vector>



bool driver::same_bytes(std::filesystem::path const & one, std::filesystem::path const & other)
{
    std::error_code ec_one, ec_other;
    if (std::filesystem::file_size(one, ec_one) != std::filesystem::file_size(other, ec_other) ||
            ec_one || ec_other)
        return false;

    std::ifstream in_one{one, std::ios::binary}, in_other{other, std::ios::binary};
    std::vector<char> block_one(65536), block_other(65536);
    while (in_one && in_other)
    {
        in_one.read(block_one.data(), block_one.size());
        in_other.read(block_other.data(), block_other.size());
        auto const end_one = block_one.begin() + in_one.gcount();
        if (in_one.gcount() != in_other.gcount() ||
                !std::equal(block_one.begin(), end_one, block_other.begin()))
            return false;
    }
    return in_one.eof() && in_other.eof();
}


bool driver::on_path(std::string const & program)
{
    char const * const path = std::getenv("PATH");
    std::istringstream folders{path == nullptr ? "" : path};
    for (std::string folder; std::getline(folders, folder, ':');)
    {
        std::filesystem::path const found = std::filesystem::path{folder} / program;
        std::error_code ec;
        if (access(found.c_str(), X_OK) == 0 && !std::filesystem::is_directory(found, ec))
            return true;
    }
    return false;
}


std::string driver::no_root()
{
    return "this program lies in no root, the folder above the bin it is started from, and a root's data "
           "is <root>/data: build_and_install.py builds the program into a root";
}
