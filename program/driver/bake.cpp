#include "bake.h"

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <system_error>
#include <thread>
#include <vector>

#include "about.h"
#include "engine_source.h"
#include "files.h"
#include "root.h"
#include "slots.h"

#ifndef MM_TOOLCHAIN_NAME
    #define MM_TOOLCHAIN_NAME ""
#endif



namespace
{
    namespace fs = std::filesystem;
    using Command = std::vector<std::string>;
    using driver::on_path;
    using driver::same_bytes;


    std::string joined(Command const & command)
    {
        std::string line;
        for (std::string const & word : command)
            line += (line.empty() ? "" : " ") + word;
        return line;
    }


    // starts a program, in the folder given when one is, and waits for it: whether it ended with the exit
    // status 0. The tests are built by the system's compiler, so they are started without a toolchain file
    bool run(Command const & command, std::string const & folder = {}, bool toolchain_file = true)
    {
        std::vector<char *> words;
        for (std::string const & word : command)
            words.push_back(const_cast<char *>(word.c_str()));
        words.push_back(nullptr);

        std::cout << std::flush;
        pid_t const child = fork();
        if (child < 0)
            return false;
        if (child == 0)
        {
            if (!toolchain_file)
                unsetenv("CMAKE_TOOLCHAIN_FILE");
            if (folder.empty() || chdir(folder.c_str()) == 0)
                execvp(words[0], words.data());
            _exit(127);
        }

        int status{-1};
        pid_t ended;
        do
            ended = waitpid(child, &status, 0);
        while (ended < 0 && errno == EINTR);
        return ended == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }


    // Ninja limits how many leaf libraries link at once; a build directory keeps the generator it was made
    // with
    Command generator_args(std::string const & build_dir)
    {
        if (fs::exists(fs::path{build_dir} / "CMakeCache.txt") || !on_path("ninja"))
            return {};
        return {"-G", "Ninja"};
    }


    // the copy can be written again, whatever the source allows
    void copy_if_changed(fs::path const & source, fs::path const & destination)
    {
        if (fs::exists(destination) && same_bytes(source, destination))
            return;
        fs::remove(destination);
        fs::copy_file(source, destination);
        fs::permissions(destination, fs::perms::owner_write, fs::perm_options::add);
    }


    // the path as a build's tools are given a folder: absolute, with one / at its end
    std::string as_folder(fs::path const & path)
    {
        std::string folder = fs::absolute(path).lexically_normal().string();
        while (folder.size() > 1 && folder.back() == '/')
            folder.pop_back();
        return folder + "/";
    }


    // where a build directory keeps the basespec its base is built from
    std::string kept_basespec(std::string const & build)
    {
        return build + "basespec";
    }


    // where a workspace keeps the budgets its data was read with, each a line of its name and its
    // value: a bake that goes on with -r reads no data, whatever budgets it names
    std::string kept_budgets(std::string const & workspace)
    {
        return workspace + "budgets";
    }


    // the lines of a small file, none when it can't be read
    std::vector<std::string> lines_of(std::string const & file)
    {
        std::vector<std::string> lines;
        std::ifstream in{file};
        for (std::string line; std::getline(in, line);)
            lines.push_back(line);
        return lines;
    }


    // the basespecs a root's data holds, by their names
    std::string names_in(fs::path const & basespecs)
    {
        std::vector<std::string> names;
        std::error_code ec;
        for (fs::directory_entry const & entry : fs::directory_iterator{basespecs, ec})
            if (entry.is_regular_file() && entry.path().filename().native().front() != '.')
                names.push_back(entry.path().filename().string());
        std::sort(names.begin(), names.end());
        std::string joined;
        for (std::string const & name : names)
            joined += (joined.empty() ? "" : ", ") + name;
        return joined.empty() ? "no basespec" : joined;
    }


    // A run that writes the workspace anew sets the earlier one aside as <build>/workspace_before, or makes
    // that folder empty when there was none, writes the new workspace in its place, where the files that
    // name their own path are right, and takes the earlier one away once the new one is whole. So a run
    // that was stopped in between left workspace_before, and the next run puts it back: the workspace is
    // whole or it isn't there, and what was compiled from it is still current. workspace_discard is the
    // earlier workspace on its way out
    std::string workspace_before(std::string const & build)
    {
        return build + "workspace_before";
    }


    std::string workspace_discard(std::string const & build)
    {
        return build + "workspace_discard";
    }


    void take_back_workspace(std::string const & build)
    {
        std::error_code ignored;
        fs::remove_all(workspace_discard(build), ignored);
        if (!fs::exists(workspace_before(build)))
            return;

        std::cout << "the last run ended before its new workspace was whole: the workspace is as it was "
                  << "before that\nrun, and -f reads the data again\n" << std::endl;
        fs::remove_all(build + "workspace", ignored);
        if (fs::is_empty(workspace_before(build)))
            fs::remove(workspace_before(build));
        else
            fs::rename(workspace_before(build), build + "workspace");
    }


    void set_workspace_aside(std::string const & build)
    {
        if (fs::exists(build + "workspace"))
            fs::rename(build + "workspace", workspace_before(build));
        else
            fs::create_directories(workspace_before(build));
        fs::create_directories(build + "workspace");
    }


    // gives each file of the new workspace that holds what it held in the earlier one its earlier
    // modification time, so only the files whose content changed are compiled again, and takes the earlier
    // workspace away
    void finish_workspace(std::string const & build)
    {
        fs::path const workspace{build + "workspace"}, before{workspace_before(build)};
        std::vector<fs::path> files;
        for (fs::directory_entry const & entry : fs::recursive_directory_iterator{workspace})
            if (entry.is_regular_file())
                files.push_back(entry.path().lexically_relative(workspace));

        std::atomic<std::size_t> next{0};
        auto const keep_times = [&]() {
            for (std::size_t i = next++; i < files.size(); i = next++)
            {
                std::error_code ec;
                fs::path const written = workspace / files[i], earlier = before / files[i];
                if (fs::is_regular_file(earlier, ec) && same_bytes(written, earlier))
                    fs::last_write_time(written, fs::last_write_time(earlier, ec), ec);
            }
        };
        std::vector<std::thread> others;
        for (unsigned i = 1; i < std::thread::hardware_concurrency(); ++i)
            others.emplace_back(keep_times);
        keep_times();
        for (std::thread & other : others)
            other.join();

        fs::rename(before, workspace_discard(build));
        fs::remove_all(workspace_discard(build));
    }


    bool run_tests(std::string const & tests, std::string const & test_build, std::string const & jobs)
    {
        std::cout << "\n\nbuild and run the matchmaker tests:\n\n" << std::endl;
        Command configure{"cmake", "-S", tests, "-B", test_build, "-DCMAKE_BUILD_TYPE=Release"};
        for (std::string const & word : generator_args(test_build))
            configure.push_back(word);
        for (Command const & command : {configure, Command{"cmake", "--build", test_build, "-j" + jobs}})
            if (!run(command, {}, false))
            {
                std::cout << "building the tests failed" << std::endl;
                return false;
            }
        if (!run({"ctest", "--output-on-failure", "-j" + jobs, "-LE", "mini_build"}, test_build, false))
        {
            std::cout << "\ntests failed (build_and_install.py -s skips them)" << std::endl;
            return false;
        }
        return true;
    }


    // the toolchain that built the program, found by its name in the root the program lies in, or what is
    // wrong with it
    std::string find_toolchain(fs::path & toolchain)
    {
        std::string const name{MM_TOOLCHAIN_NAME};
        if (name.empty())
            return "this program was built by the system's compiler and names no toolchain to bake with: "
                   "-S bakes with the system's compiler";

        toolchain = program_root() / "toolchain" / name;
        if (!fs::exists(toolchain / "bin" / "clang++"))
            return "no toolchain at " + toolchain.string() + ", where this program's root keeps the one "
                   "that built it: build_and_install.py makes it whole, and -S bakes with the system's "
                   "compiler";
        return {};
    }


    int baked(driver::Bake const & bake)
    {
        fs::path const base_dir = program_root() / "bases" / bake.base;
        fs::path const basespecs = program_root() / "data" / "basespecs";
        std::string const build = as_folder(base_dir / "build");
        std::string const source = build + "source/", matchmaker = source + "matchmaker/";
        // matchable is installed into the build directory, where the data reader and the libraries find
        // it whichever slot a run installs into, and where its tests stay
        std::string const matchable = build + "matchable_install";
        unsigned const processors = std::max(1u, std::thread::hardware_concurrency());
        std::string const jobs = bake.jobs.empty() ? std::to_string(processors) : bake.jobs;
        std::string linker = bake.linker;

        if (bake.incremental && !fs::is_regular_file(kept_basespec(build)))
        {
            std::cout << build << " keeps no basespec, the file basespec that says what its library is built "
                      << "from, so it\nholds no build for -r or -f to go on with: --bake=" << bake.base
                      << " alone builds from nothing" << std::endl;
            return 1;
        }
        fs::path toolchain;
        std::string const toolchain_problem = bake.system_compiler ? "" : find_toolchain(toolchain);
        if (!toolchain_problem.empty())
        {
            std::cout << toolchain_problem << std::endl;
            return 1;
        }
        fs::path const root_data = program_root() / "data";
        if (!fs::is_directory(root_data))
        {
            std::cout << "no data at " << root_data.string() << ": --fill=<folder> fills it from a folder "
                      << "that holds data" << std::endl;
            return 1;
        }
        fs::path const basespec_in_root = basespecs / bake.base;
        if (!bake.incremental && !fs::is_regular_file(basespec_in_root))
        {
            std::cout << "no basespec " << bake.base << " in " << basespecs.string() << ", which holds "
                      << names_in(basespecs) << std::endl;
            return 1;
        }
        if (bake.incremental && fs::is_regular_file(basespec_in_root) &&
                !same_bytes(basespec_in_root, kept_basespec(build)))
            std::cout << basespec_in_root.string() << " differs from the basespec this build keeps, which "
                      << "-r and -f go on with:\n--bake=" << bake.base << " alone builds from the basespec "
                      << "as it is now" << std::endl;

        // cmake reads its toolchain file from the environment, so matchable's and the data reader's build
        // scripts configure with the toolchain too
        if (!bake.system_compiler)
        {
            std::string const toolchain_file = matchmaker + "workspace_common/pinned_toolchain.cmake";
            setenv("MM_TOOLCHAIN", toolchain.c_str(), 1);
            setenv("CMAKE_TOOLCHAIN_FILE", toolchain_file.c_str(), 1);
            if (linker.empty())
                linker = "lld";
        }
        // the log is named in the environment, so a new log keeps the compile commands
        if (!bake.time_compiles.empty())
        {
            std::string const launcher = "python3;" + matchmaker + "scripts/time_compile.py";
            setenv("CMAKE_CXX_COMPILER_LAUNCHER", launcher.c_str(), 1);
            setenv("MM_TIME_COMPILES", bake.time_compiles.c_str(), 1);
            std::cout << "timing each compile into " << bake.time_compiles.string() << std::endl;
        }

        try
        {
            std::error_code const not_written = std::make_error_code(std::errc::io_error);
            std::string content;
            if (!bake.incremental)
            {
                std::ifstream given{basespec_in_root, std::ios::binary};
                content.assign(std::istreambuf_iterator<char>{given}, std::istreambuf_iterator<char>{});
                if (!given)
                    throw fs::filesystem_error{"the basespec", basespec_in_root, not_written};
                if (fs::exists(build))
                    std::cout << "starting from nothing, removing " << build << "; -r goes on with it"
                              << std::endl;
                fs::remove_all(build);
            }
            fs::create_directories(build);
            if (!bake.incremental)
            {
                std::ofstream kept{kept_basespec(build), std::ios::binary};
                kept << content;
                if (!kept.flush())
                    throw fs::filesystem_error{"the basespec", kept_basespec(build), not_written};
            }
        }
        catch (fs::filesystem_error const &)
        {
            std::cout << "Failed to create matchmaker build directory '" << build << "'" << std::endl;
            return 1;
        }

        std::cout << "building from the source this program carries, written to " << source << std::endl;
        std::string const source_problem = driver::write_engine_source(source);
        if (!source_problem.empty())
        {
            std::cout << source_problem << std::endl;
            return 1;
        }

        std::string const workspace = build + "workspace/";
        take_back_workspace(build);
        bool const workspace_exists = fs::exists(workspace);
        auto const copy_cmake_files = [&]() {
            for (char const * name : {"CMakeLists.txt", "config.cmake.in"})
                copy_if_changed(matchmaker + "workspace_common/" + name, workspace + name);
        };
        if (workspace_exists)
            copy_cmake_files();

        // a build that doesn't continue an earlier one starts with the tests and matchable; the data
        // reader, which fills the workspace, runs for it too, and again whenever -f asks
        bool const new_build = !bake.incremental || !workspace_exists;
        bool const reader_runs = new_build || bake.fresh_data;
        if (reader_runs)
        {
            bool const tests_given = new_build && !bake.tests.empty();
            if (tests_given && !run_tests(bake.tests.string(), build + "test_build", jobs))
                return 1;

            if (new_build)
            {
                // matchable first, which is installed with matchmaker. Its script builds its tests
                // with it, installs them beside it and runs them there, and fails when one of them does
                std::cout << "\n\nbuild and install matchable:\n\n" << std::endl;
                if (!run({"python3", source + "matchable/scripts/build_and_install.py", "-j" + jobs, "-t",
                          "-b", build + "matchable_build", "-i", matchable}))
                {
                    std::cout << "matchable's build or its tests failed" << std::endl;
                    return 1;
                }
            }

            // the data reader's build unpacks the data into its install
            std::cout << "\n\nbuild and install the data reader:\n\n" << std::endl;
            std::string const reader = build + "data_reader_install";
            Command build_reader{
                "python3", matchmaker + "data_reader/scripts/build_and_install.py", "-j" + jobs,
                "-b", build + "data_reader_build", "-i", reader, "-m", matchable + "/lib/matchable/cmake",
                "--data-dir=" + root_data.string(),
            };
            if (bake.incremental)
                build_reader.push_back("-r");
            if (bake.debug)
                build_reader.push_back("-d");
            if (!run(build_reader))
            {
                std::cout << "data reader failed to build\ncommand was: " << joined(build_reader)
                          << std::endl;
                return 1;
            }
            std::string const data = reader + "/share/matchmaker/data_reader/data";

            // the workspace is written anew from here on
            set_workspace_aside(build);
            copy_cmake_files();

            std::cout << "\n\nimporting datasets...\n" << std::endl;
            std::string const datasets = workspace + "datasets";
            Command const import_datasets{reader + "/bin/import_datasets", data, datasets};
            if (!run(import_datasets))
            {
                std::cout << "\nimport_datasets failed\n  run command was: " << joined(import_datasets)
                          << std::endl;
                return 1;
            }

            // each dataset written by hand is baked beside them, a fork after its parent, for the base
            std::cout << "\n\nbaking datasets...\n" << std::endl;
            Command const bake_datasets{reader + "/bin/bake_datasets", data, datasets, kept_basespec(build)};
            if (!run(bake_datasets))
            {
                std::cout << "\nbake_datasets failed\n  run command was: " << joined(bake_datasets)
                          << std::endl;
                return 1;
            }

            // the data reader writes the leaves and the generated arrays into the workspace
            std::cout << "\n\nreading data...\n" << std::endl;
            Command const read_data{
                reader + "/bin/data_reader", data, datasets, kept_basespec(build), workspace, jobs,
                bake.leaf_budget, bake.array_budget, bake.array_form,
            };
            if (!run(read_data))
            {
                std::cout << "\ndata_reader failed\n\nbuild command was: " << joined(build_reader)
                          << "\n  run command was: " << joined(read_data) << std::endl;
                return 1;
            }
            std::ofstream budgets{kept_budgets(workspace)};
            budgets << "leaf_budget " << bake.leaf_budget << "\narray_budget " << bake.array_budget << "\n";
            if (!budgets.flush())
            {
                std::cout << kept_budgets(workspace) << " can't be written" << std::endl;
                return 1;
            }
            std::cout << "\n\nmatchables are ready!" << std::endl;
        }

        // code for the leaves the reader filled; a build that goes on from its workspace gets the leaf
        // table alone, which generate_code.py writes when it is out of date
        Command generate_code{
            "python3", matchmaker + "scripts/generate_code.py", "-w", workspace,
            "-l", workspace + "leaf_list",
        };
        if (!reader_runs)
            generate_code.push_back("-p");
        if (!run(generate_code))
        {
            std::cout << "generate_code.py failed" << std::endl;
            return 1;
        }
        if (reader_runs)
            finish_workspace(build);

        std::cout << "\n\nMATCHMAKER!\n\nbegin matchmaker build - this will take a while...\n\n"
                  << std::endl;
        // a retained build directory caches the compile launcher, so each configure sets it again. The
        // install is given its slot when it runs, so one build directory serves both
        char const * const launcher = std::getenv("CMAKE_CXX_COMPILER_LAUNCHER");
        Command configure{"cmake"};
        for (std::string const & word : generator_args(build))
            configure.push_back(word);
        for (std::string const & word : {
                "-DCMAKE_CXX_COMPILER_LAUNCHER=" + std::string{launcher == nullptr ? "" : launcher},
                std::string{"-DCMAKE_BUILD_TYPE="} + (bake.debug ? "Debug" : "Release"),
                "-DMATCHMAKER_ROOT=" + matchmaker,
                std::string{"-DEXPORT_ALL="} + (bake.export_all ? "ON" : "OFF"),
                "-DMM_LINKER=" + linker,
                "-DARRAY_FORM=" + bake.array_form,
                "-Dmatchable_DIR=" + matchable + "/lib/matchable/cmake",
                workspace})
            configure.push_back(word);
        if (!run(configure, build))
        {
            std::cout << "cmake failed" << std::endl;
            return 1;
        }
        if (!run({"cmake", "--build", ".", "-j", jobs}, build))
        {
            std::cout << "build failed" << std::endl;
            return 1;
        }

        std::string const slot = driver::next_slot(base_dir);
        std::string const into = (base_dir / slot).string();
        std::cout << "\n\ninstalling into slot " << slot << ": " << into << "\n" << std::endl;
        // the slot holds the base of two bakes before, with the units made from it. Of matchable it takes
        // the headers and the libraries as the build directory holds them installed, and none of its tests
        fs::remove_all(into);
        std::error_code not_copied;
        fs::create_directories(into, not_copied);
        for (char const * part : {"/include", "/lib"})
            if (!not_copied)
                fs::copy(matchable + part, into + part, fs::copy_options::recursive, not_copied);
        if (not_copied)
            std::cout << "matchable was not copied from " << matchable << ": " << not_copied.message()
                      << std::endl;
        if (not_copied || !run({"cmake", "--install", ".", "--prefix", into}, build))
        {
            std::cout << "install failed" << std::endl;
            return 1;
        }
        // the configure wrote the compiler's kind and version, and stopped at an array form the
        // workspace wasn't written in
        std::vector<std::pair<std::string, std::string>> said{
            {"toolchain", bake.system_compiler ? "system" : MM_TOOLCHAIN_NAME},
        };
        std::vector<std::string> const compiler = lines_of(build + "compiler");
        if (compiler.size() == 2)
        {
            said.push_back({"compiler", compiler[0]});
            said.push_back({"compiler_version", compiler[1]});
        }
        said.push_back({"debug", bake.debug ? "1" : "0"});
        said.push_back({"export", bake.export_all ? "1" : "0"});
        for (std::string const & budget : lines_of(kept_budgets(workspace)))
            said.push_back({budget.substr(0, budget.find(' ')), budget.substr(budget.find(' ') + 1)});
        said.push_back({"array_form", bake.array_form});
        std::string const about_problem = driver::write_about(
            fs::path{into} / "about", kept_basespec(build), workspace + "datasets", said
        );
        if (!about_problem.empty())
        {
            std::cout << about_problem << std::endl;
            return 1;
        }
        driver::name_newest(base_dir, slot);
        std::cout << "\nthe base " << bake.base << " is baked: slot " << slot << " of "
                  << base_dir.string() << std::endl;
        return 0;
    }
}


int driver::bake(Bake const & bake)
{
    try
    {
        return baked(bake);
    }
    catch (std::filesystem::filesystem_error const & error)
    {
        std::cout << error.what() << std::endl;
        return 1;
    }
}
