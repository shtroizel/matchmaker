#include "root.h"

#include <system_error>



std::filesystem::path program_root()
{
    std::error_code ec;
    std::filesystem::path const bin = std::filesystem::read_symlink("/proc/self/exe", ec).parent_path();
    if (ec || bin.filename() != "bin")
        return {};
    return bin.parent_path();
}
