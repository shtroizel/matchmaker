#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <utility>
#include <vector>



/*
    The bases of the program's root. A base lies in <root>/bases/<base> and is named as its folder is. The
    file newest there names the slot that holds the base as it was baked last, and that slot's file about
    says what was baked. The base chosen last is one line, its name, in <root>/state/chosen: a base opened
    in an interface is written there, and a start that names no base opens it.
*/

namespace bases
{
    // what a slot's file about holds, in the file's order: its attributes, and each dataset of the
    // basespec with the values the file gives it
    struct About
    {
        struct Dataset
        {
            std::string name;
            std::vector<std::pair<std::string, std::string>> values;
        };

        std::vector<std::pair<std::string, std::string>> attributes;
        std::vector<Dataset> datasets;

        // an attribute's value, empty for one the file doesn't hold
        std::string attribute(std::string const & name) const;
    };

    // a base of the root: the slot its file newest names, empty for a base not baked yet, and what that
    // slot's about holds, nothing for a slot that has none
    struct Base
    {
        std::string name;
        std::string slot;
        About about;
    };

    // whether the text can name a base: the name of a folder, and so no path
    bool names_a_base(std::string const & name);

    // what the file holds; nothing for a file that is missing or doesn't load
    About read_about(std::filesystem::path const & about);

    // the root's bases in the order of their names
    std::vector<Base> all();

    // one line for each of the bases given: a mark for the open one, the name, when it was baked, the
    // engine's version, and debug for a debug bake. A base not baked yet says so, and one whose slot has
    // no about shows its name alone. For no base, the one line that says the root has none yet
    std::vector<std::string> lines(std::vector<Base> const & found);

    // every line of what a base's about holds, in the file's order: each attribute as its name and its
    // value in two columns, an empty line, then each dataset with the values the file gives it. A base
    // not baked yet, and one whose slot has no about that can be read, say so in one line
    std::vector<std::string> about_lines(Base const & base);

    // about_lines() of the base named. A name the root has no base for says so in the line open() gives
    std::vector<std::string> about_lines(std::string const & name);

    // Opens the base named, the slot its newest names, in place of the one open. Gives what is wrong, or
    // nothing. A name the root has no base for, and a base not baked yet, leave the open one open
    std::string open(std::string const & name);

    // open() with the caller's own way to load, as one that draws while the library loads: load is handed
    // the library of a base that has one, and gives the loader's error or nothing, as
    // matchmaker::set_library() does
    std::string open(std::string const & name, std::function<char const * (char const *)> const & load);

    // the name of the open base, empty when none is open or the open library lies in no base of the root
    std::string opened();

    // the base chosen last, empty when none was
    std::string chosen();

    // Writes the base as the one chosen last: beside the file's place, then moved onto it. Gives what is
    // wrong, or nothing
    std::string choose(std::string const & name);
}
