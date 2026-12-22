#include "slots.h"

#include <unistd.h>

#include <fstream>
#include <system_error>



std::string driver::next_slot(std::filesystem::path const & base_dir)
{
    std::ifstream newest{base_dir / "newest"};
    std::string named;
    std::getline(newest, named);
    return named == "A" ? "B" : "A";
}


void driver::name_newest(std::filesystem::path const & base_dir, std::string const & slot)
{
    std::filesystem::path const beside = base_dir / (".newest." + std::to_string(getpid()) + ".naming");
    {
        std::ofstream written{beside, std::ios::binary};
        written << slot << "\n";
        if (!written.flush())
            throw std::filesystem::filesystem_error{
                "the file newest", beside, std::make_error_code(std::errc::io_error)
            };
    }
    std::filesystem::rename(beside, base_dir / "newest");
}
