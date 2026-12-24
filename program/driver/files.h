#pragma once

#include <filesystem>
#include <string>



namespace driver
{
    // whether two files hold the same bytes; a file that can't be read holds no other's
    bool same_bytes(std::filesystem::path const & one, std::filesystem::path const & other);

    // whether the PATH holds a program of that name
    bool on_path(std::string const & program);

    // what a bake or a fill says when the program lies in no root, which is where both find the data
    std::string no_root();
}
