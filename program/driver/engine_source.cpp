#include "engine_source.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <system_error>
#include <vector>

#include "carry.h"



namespace
{
    namespace fs = std::filesystem;


    std::size_t size_of(driver::CarriedFile const & file)
    {
        return static_cast<std::size_t>(file.end - file.begin);
    }


    // whether path is a file of its own, no link, that holds the carried bytes
    bool holds(fs::path const & path, driver::CarriedFile const & file)
    {
        std::error_code ec;
        if (!fs::is_regular_file(fs::symlink_status(path, ec)) || fs::file_size(path, ec) != size_of(file))
            return false;

        std::ifstream in(path, std::ios::binary);
        char block[65536];
        for (std::size_t compared = 0; compared < size_of(file); compared += in.gcount())
        {
            in.read(block, std::min(sizeof(block), size_of(file) - compared));
            if (in.gcount() == 0 || 0 != std::memcmp(block, file.begin + compared, in.gcount()))
                return false;
        }
        return true;
    }


    bool carries_file(std::string const & name)
    {
        for (driver::CarriedFile const & file : driver::engine_source())
            if (name == file.name)
                return true;
        return false;
    }


    bool carries_folder(std::string const & name)
    {
        std::string const within = name + "/";
        for (driver::CarriedFile const & file : driver::engine_source())
            if (0 == std::strncmp(within.c_str(), file.name, within.size()))
                return true;
        return false;
    }


    // removes what lies under folder and is no file and no folder of the engine's source; a link is
    // removed and never followed
    std::string remove_strangers(fs::path const & folder)
    {
        std::error_code ec;
        std::vector<fs::path> strangers;
        for (fs::recursive_directory_iterator at(folder, ec), end; !ec && at != end; at.increment(ec))
        {
            std::string const name = at->path().lexically_relative(folder).generic_string();
            bool const is_folder = fs::is_directory(at->symlink_status(ec));
            if (is_folder ? carries_folder(name) : carries_file(name))
                continue;

            strangers.push_back(at->path());
            if (is_folder)
                at.disable_recursion_pending();
        }
        if (ec)
            return "can't read " + folder.string() + ": " + ec.message();

        for (fs::path const & stranger : strangers)
        {
            fs::remove_all(stranger, ec);
            if (ec)
                return "can't remove " + stranger.string() + ": " + ec.message();
        }
        return {};
    }


    // written beside its place under a name no carried file has, then moved onto it, so the place holds
    // the whole file or what it held, and a read-only file there is replaced
    std::string write_file(fs::path const & path, driver::CarriedFile const & file)
    {
        std::error_code ec;
        fs::path const beside = path.parent_path() / ("." + path.filename().string() + ".written");
        fs::create_directories(path.parent_path(), ec);
        if (!ec)
            fs::remove(beside, ec);
        if (ec)
            return "can't write " + path.string() + ": " + ec.message();

        std::ofstream out(beside, std::ios::binary);
        out.write(file.begin, static_cast<std::streamsize>(size_of(file)));
        out.close();
        if (!out)
            return "can't write " + path.string();

        fs::permissions(beside, fs::perms::owner_read | fs::perms::group_read | fs::perms::others_read, ec);
        if (!ec)
            fs::rename(beside, path, ec);
        if (ec)
            return "can't write " + path.string() + ": " + ec.message();
        return {};
    }
}


std::span<driver::CarriedFile const> driver::engine_source()
{
    return {carried, carried_count};
}


std::string driver::write_engine_source(fs::path const & folder)
{
    std::error_code ec;
    fs::create_directories(folder, ec);
    if (ec)
        return "can't make " + folder.string() + ": " + ec.message();

    std::string problem = remove_strangers(folder);
    for (CarriedFile const & file : engine_source())
    {
        if (!problem.empty())
            break;
        if (!holds(folder / file.name, file))
            problem = write_file(folder / file.name, file);
    }
    return problem;
}
