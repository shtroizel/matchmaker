#include "bases.h"

#include <unistd.h>

#include <algorithm>
#include <fstream>
#include <system_error>
#include <tuple>

#include "matchable/MatchableMaker.h"
#include "matchable/matchable.h"
#include "matchmaker.h"
#include "root.h"

namespace fs = std::filesystem;



namespace
{
    // the first line of a file, nothing for one that can't be read
    std::string first_line(fs::path const & file)
    {
        std::ifstream in{file};
        std::string line;
        std::getline(in, line);
        return line;
    }


    // the slot a base's file newest names, nothing for a base that has no such file or names no slot
    std::string newest_slot(fs::path const & base_dir)
    {
        std::string const named = first_line(base_dir / "newest");
        return named == "A" || named == "B" ? named : "";
    }


    // a value as the file gives it, without the quotes a string has around it there
    std::string without_quotes(std::string const & value)
    {
        if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
            return value.substr(1, value.size() - 2);
        return value;
    }


    std::string not_baked(std::string const & name)
    {
        return "the base " + name + " is not baked yet: --bake=" + name + " bakes it";
    }


    std::string no_base_named(std::string const & name, std::vector<bases::Base> const & found)
    {
        std::string names;
        for (bases::Base const & base : found)
            names += (names.empty() ? "" : ", ") + base.name;
        return "the root has no base named " + name +
               (names.empty() ? ", and no base yet: --bake=<base> bakes one" : ": its bases are " + names);
    }
}


std::string bases::About::attribute(std::string const & name) const
{
    for (auto const & attribute : attributes)
        if (attribute.first == name)
            return attribute.second;
    return {};
}


bool bases::names_a_base(std::string const & name)
{
    return !name.empty() && name.front() != '.' && name.find('/') == std::string::npos;
}


bases::About bases::read_about(fs::path const & about)
{
    matchable::MatchableMaker maker;
    if (maker.load(about.string()) != matchable::load__status::success::grab())
        return {};

    About read;
    read.attributes = maker.attributes;
    auto const found = maker.matchables.find("basespec");
    if (found == maker.matchables.end())
        return read;
    for (matchable::MatchableVariant const & entry : found->second->variants())
    {
        About::Dataset dataset{matchable::escapable::unescape_all(entry.variant_name), {}};
        for (auto const & property : entry.properties)
            if (!std::get<1>(property).empty())
                dataset.values.push_back({std::get<0>(property), without_quotes(std::get<1>(property))});
        read.datasets.push_back(dataset);
    }
    return read;
}


std::vector<bases::Base> bases::all()
{
    std::vector<Base> found;
    std::error_code ec;
    for (fs::directory_iterator entry{program_root() / "bases", ec}, end; !ec && entry != end;
            entry.increment(ec))
    {
        std::string const name = entry->path().filename().string();
        std::error_code not_a_folder;
        if (!names_a_base(name) || !entry->is_directory(not_a_folder))
            continue;
        std::string const slot = newest_slot(entry->path());
        found.push_back({name, slot, slot.empty() ? About{} : read_about(entry->path() / slot / "about")});
    }
    std::sort(found.begin(), found.end(), [](Base const & a, Base const & b) { return a.name < b.name; });
    return found;
}


std::vector<std::string> bases::lines(std::vector<Base> const & found)
{
    if (found.empty())
        return {"the root has no base yet: --bake=<base> bakes one"};

    std::string const open_now = opened();
    std::size_t widest{0};
    for (Base const & base : found)
        widest = std::max(widest, base.name.size());

    std::vector<std::string> lines;
    for (Base const & base : found)
    {
        std::vector<std::string> said;
        if (base.slot.empty())
            said.push_back("not baked");
        if (!base.about.attribute("baked").empty())
            said.push_back("baked " + base.about.attribute("baked"));
        if (!base.about.attribute("engine_version").empty())
            said.push_back("engine " + base.about.attribute("engine_version"));
        if (base.about.attribute("debug") == "1")
            said.push_back("debug");

        std::string line = (base.name == open_now ? "* " : "  ") + base.name;
        if (!said.empty())
            line.resize(2 + widest, ' ');
        for (std::string const & piece : said)
            line += "  " + piece;
        lines.push_back(line);
    }
    return lines;
}


std::vector<std::string> bases::about_lines(Base const & base)
{
    if (base.slot.empty())
        return {not_baked(base.name)};
    if (base.about.attributes.empty() && base.about.datasets.empty())
        return {"the base " + base.name + " has no about that can be read in its slot " + base.slot};

    std::size_t widest{0};
    for (auto const & attribute : base.about.attributes)
        widest = std::max(widest, attribute.first.size());

    std::vector<std::string> lines;
    for (auto const & attribute : base.about.attributes)
    {
        std::string line = attribute.first;
        line.resize(widest, ' ');
        lines.push_back(line + "  " + attribute.second);
    }
    if (!lines.empty() && !base.about.datasets.empty())
        lines.push_back({});
    for (About::Dataset const & dataset : base.about.datasets)
    {
        std::string line = dataset.name;
        for (auto const & value : dataset.values)
            line += "  " + value.first + "=" + value.second;
        lines.push_back(line);
    }
    return lines;
}


std::vector<std::string> bases::about_lines(std::string const & name)
{
    std::vector<Base> const found = all();
    auto const named = std::find_if(
        found.begin(), found.end(), [&name](Base const & base) { return base.name == name; }
    );
    if (named == found.end())
        return {no_base_named(name, found)};
    return about_lines(*named);
}


std::string bases::open(std::string const & name)
{
    return open(name, matchmaker::set_library);
}


std::string bases::open(std::string const & name, std::function<char const * (char const *)> const & load)
{
    fs::path const base_dir = program_root() / "bases" / name;
    std::error_code ec;
    if (!names_a_base(name) || !fs::is_directory(base_dir, ec))
        return no_base_named(name, all());
    std::string const slot = newest_slot(base_dir);
    if (slot.empty())
        return not_baked(name);

    fs::path const library = base_dir / slot / "lib" / "matchmaker" / "libmatchmaker.so";
    char const * const error = load(library.c_str());
    if (error != nullptr)
        return "the base " + name + " doesn't open: " + error;
    return {};
}


std::string bases::opened()
{
    fs::path const library{matchmaker::library()};
    if (library.empty())
        return {};
    fs::path const in_bases = library.lexically_relative(program_root() / "bases");
    if (in_bases.empty() || !names_a_base(in_bases.begin()->string()))
        return {};
    return in_bases.begin()->string();
}


std::string bases::chosen()
{
    return first_line(program_root() / "state" / "chosen");
}


std::string bases::choose(std::string const & name)
{
    fs::path const state = program_root() / "state";
    fs::path const beside = state / (".chosen." + std::to_string(getpid()) + ".choosing");
    std::error_code ec;
    fs::create_directories(state, ec);
    if (!ec)
    {
        std::ofstream written{beside, std::ios::binary};
        written << name << "\n";
        if (!written.flush())
            ec = std::make_error_code(std::errc::io_error);
    }
    if (!ec)
        fs::rename(beside, state / "chosen", ec);
    if (!ec)
        return {};
    std::error_code not_removed;
    fs::remove(beside, not_removed);
    return "the base chosen last is not written, " + (state / "chosen").string() + ": " + ec.message();
}
