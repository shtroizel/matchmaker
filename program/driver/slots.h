#pragma once

#include <filesystem>
#include <string>



/*
    A base of a root lies in <root>/bases/<base>: its build directory, build, and two slots, A and B, each
    an install whole. The file newest there, one line, names the slot that holds the base as it was baked
    last. A bake installs into the other slot and names it in newest once it is whole, so the slot a
    program has open is never written, and the slot before stays the way back.
*/

namespace driver
{
    // the slot a bake of the base installs into: the one its file newest doesn't name, A for a base
    // that has no such file
    std::string next_slot(std::filesystem::path const & base_dir);

    // names the slot in the base's file newest, which is written beside its place and moved onto it
    void name_newest(std::filesystem::path const & base_dir, std::string const & slot);
}
