#pragma once

#include <filesystem>
#include <string>
#include <utility>
#include <vector>



/*
    A slot's file about says what the base in it is, as matchable text a person can read: the basespec the
    base was baked from, each dataset of it with the SHA-256 of the dataset as it was baked (a book has
    none), and as attributes after the basespec's own engine_version and engine_commit, the version and the
    commit of the engine this program carries, then what the bake says of itself, and baked, the time of
    the bake as UTC. The commit has a + after it when the tree the program was built from held changes,
    and is left out for a tree that is no clone. A bake says its toolchain, the compiler's kind and
    version, and the settings that make the base what it is: debug, export, the two budgets its data was
    read with, and the array form.
*/

namespace driver
{
    // Writes about from the basespec a build directory keeps and the datasets of its workspace, with what
    // the bake says of itself as attributes in the order given. Gives what is wrong, or nothing
    std::string write_about(
        std::filesystem::path const & about,
        std::filesystem::path const & kept_basespec,
        std::filesystem::path const & datasets,
        std::vector<std::pair<std::string, std::string>> const & said
    );
}
