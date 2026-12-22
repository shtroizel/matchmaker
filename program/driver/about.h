#pragma once

#include <filesystem>
#include <string>



/*
    A slot's file about says what the base in it is, as matchable text a person can read: the list the
    base was baked from, each dataset of it with the SHA-256 of the dataset as it was baked (a book has
    none), and as attributes after the list's own engine_version and engine_commit, the version and the
    commit of the engine this program carries, toolchain, and baked, the time of the bake as UTC. The
    commit has a + after it when the tree the program was built from held changes, and is left out for a
    tree that is no clone.
*/

namespace driver
{
    // Writes about from the list a build directory keeps and the datasets of its workspace. The
    // toolchain is named as given. Gives what is wrong, or nothing
    std::string write_about(
        std::filesystem::path const & about,
        std::filesystem::path const & kept_list,
        std::filesystem::path const & datasets,
        std::string const & toolchain
    );
}
