#include "fill.h"

#include <unistd.h>

#include <algorithm>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#include "files.h"
#include "root.h"



namespace
{
    namespace fs = std::filesystem;


    // the origin's files by their names from there, in order, without the names that begin with a dot
    std::vector<fs::path> files_of(fs::path const & origin)
    {
        std::vector<fs::path> files;
        fs::recursive_directory_iterator const end;
        for (fs::recursive_directory_iterator at{origin}; at != end; ++at)
        {
            if (at->path().filename().native().front() == '.')
            {
                if (at->is_directory())
                    at.disable_recursion_pending();
                continue;
            }
            if (at->is_regular_file())
                files.push_back(at->path().lexically_relative(origin));
        }
        std::sort(files.begin(), files.end());
        return files;
    }


    // The file is written beside its place, under a name that begins with a dot, and moved onto it: a fill
    // that is stopped leaves each file whole or as it was, and a basespec never half written, which no later
    // fill would put right. The root's person can write every file
    void bring(fs::path const & from, fs::path const & to)
    {
        fs::create_directories(to.parent_path());
        fs::path const beside =
            to.parent_path() / ("." + to.filename().string() + "." + std::to_string(getpid()) + ".filling");
        try
        {
            fs::copy_file(from, beside, fs::copy_options::overwrite_existing);
            fs::permissions(beside, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::add);
            fs::rename(beside, to);
        }
        catch (fs::filesystem_error const &)
        {
            std::error_code ignored;
            fs::remove(beside, ignored);
            throw;
        }
    }


    int filled(fs::path const & origin, fs::path const & data)
    {
        std::size_t written{0}, as_they_were{0};
        for (fs::path const & file : files_of(origin))
        {
            fs::path const from = origin / file, to = data / file;
            bool const there = fs::exists(to);
            if (there && driver::same_bytes(from, to))
            {
                ++as_they_were;
            }
            else if (there && file.has_parent_path() && *file.begin() == "basespecs")
            {
                std::cout << to.string() << " is this root's own basespec and differs from the origin's: it "
                          << "stays as it is" << std::endl;
            }
            else
            {
                bring(from, to);
                ++written;
            }
        }
        fs::create_directories(data);
        std::cout << data.string() << " is filled from " << origin.string() << ": " << written
                  << (written == 1 ? " file" : " files") << " written, " << as_they_were
                  << " as they were" << std::endl;
        return 0;
    }
}


int driver::fill(std::filesystem::path const & origin)
{
    if (program_root().empty())
    {
        std::cout << no_root() << std::endl;
        return 1;
    }
    try
    {
        return filled(origin, program_root() / "data");
    }
    catch (std::filesystem::filesystem_error const & error)
    {
        std::cout << error.what() << std::endl;
        return 1;
    }
}
