#include "bake_options.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <ostream>
#include <sstream>

#include "matchable/matchable.h"



// the options of a fill and of a bake in the order of the usage, each by its long name, with its letter
// when it has one, the name of its value when it takes one, and its lines in the usage
PROPERTYx3_MATCHABLE(
    std::string, letter,
    std::string, value_name,
    std::string, usage,
    BakeOption,
    _mns__mns_fill,
    _mns__mns_base,
    _mns__mns_incremental,
    _mns__mns_fresh_mns_data,
    _mns__mns_build_mns_dir,
    _mns__mns_install_mns_dir,
    _mns__mns_tests,
    _mns__mns_jobs,
    _mns__mns_system_mns_compiler,
    _mns__mns_debug,
    _mns__mns_export,
    _mns__mns_linker,
    _mns__mns_leaf_mns_budget,
    _mns__mns_array_mns_budget,
    _mns__mns_array_mns_form,
    _mns__mns_time_mns_compiles
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_fill, value_name, "folder")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_fill, usage,
    "fill the root's data, <root>/data, from a folder that holds data as a root keeps it: the sources as "
    "their archives, and the lists in its folder lists\n"
    "* a file comes in where the root has none of its name, or one with other bytes\n"
    "* a list comes in only where the root has none of its name: a list in a root is its person's\n"
    "* nothing the root holds is removed, and a name that begins with a dot stays behind\n"
    "* another root's data can be the folder\n"
    "* with a library asked for, the fill comes first; given twice, the later folder is the one\n"
    "* build_and_install.py gives the data of its tree, matchmaker/data_reader/data"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_base, value_name, "file")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_base, usage,
    "build a library from nothing: the base, the file that lists the datasets and the books it is built "
    "from\n"
    "* the build directory is removed first; it keeps its base, which -r and -f go on with, and the "
    "base is installed beside the library\n"
    "* relative paths are relative to the current directory\n"
    "* every build installs under the same names, so give each base its own build directory and "
    "install directory"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_incremental, letter, "-r")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_incremental, usage,
    "go on with the build directory as it stands\n"
    "* compiles what is out of date and links what that changes\n"
    "* the data stays as it was read, and -f reads it again\n"
    "* the leaf table is written again when it is out of date\n"
    "* builds the base the build directory keeps\n"
    "* a build directory that keeps no base, or that was made in two stages (it has a second "
    "directory <build-dir>_stage_0), is built from nothing: --base in place of -r"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_fresh_mns_data, letter, "-f")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_fresh_mns_data, usage,
    "go on with the build directory, and read the data again\n"
    "* implies -r\n"
    "* the importers and the data reader run again, the reader built first from what changed in its "
    "sources, and the workspace is written anew\n"
    "* a file that holds what it held keeps its time, so only what changed is compiled again\n"
    "* the earlier workspace is kept until the new one is whole: after a run that ended before that, "
    "the next run goes on from the earlier workspace"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_build_mns_dir, letter, "-b")
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_build_mns_dir, value_name, "dir")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_build_mns_dir, usage,
    "the library's build directory\n"
    "* the engine's source this program carries is written into its folder source, read-only, and the "
    "build reads it there"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_install_mns_dir, letter, "-i")
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_install_mns_dir, value_name, "dir")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_install_mns_dir, usage, "the library's install directory"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_tests, value_name, "dir")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_tests, usage,
    "tests to build and run before a build from nothing: a folder that holds a CMake project\n"
    "* built in Release in <build-dir>/test_build, with the system's compiler\n"
    "* every label but mini_build, which is a whole build\n"
    "* build_and_install.py gives the tests of its tree, matchmaker/test, unless it has -s"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_jobs, letter, "-j")
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_jobs, value_name, "n")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_jobs, usage, "max jobs (default: the processor count)"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_system_mns_compiler, letter, "-S")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_system_mns_compiler, usage,
    "build with the system's compiler in place of the toolchain that built this program\n"
    "* cmake's choice, which CC and CXX in the environment set\n"
    "* links with gold when installed, unless --linker\n"
    "* without -S the toolchain in <root>/toolchain builds matchable, the data reader and the "
    "libraries with its clang, lld and libc++, and libc++ is linked into each library, so the "
    "install loads into programs built with any compiler\n"
    "* the tests build with the system's compiler"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_debug, letter, "-d")
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_debug, usage, "debug build")
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_export, letter, "-e")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_export, usage,
    "export every symbol, for loading units of words at run time\n"
    "* units are compiled with MATCHABLE_UNLOADABLE against the type header installed per leaf in "
    "leaf_types/\n"
    "* programs start slower and the link needs more memory"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_linker, value_name, "linker")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_linker, usage,
    "linker for the matchmaker libraries\n"
    "* gold, lld, mold, or another name the compiler takes as -fuse-ld=<linker>\n"
    "* without it, the toolchain's lld\n"
    "* with -S and without it, gold when installed"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_leaf_mns_budget, value_name, "words")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_leaf_mns_budget, usage,
    "the most words in a leaf (default 170)\n"
    "* leaves are cut by content (leaf_cuts.h)\n"
    "* smaller budgets give more, smaller leaves (mini builds)"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_array_mns_budget, value_name, "ints")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_array_mns_budget, usage,
    "the most ints in a compiled file of the generated arrays (default 1000000)\n"
    "* the data reader cuts its arrays to fit, so each file compiles within bounded memory however "
    "many books\n"
    "* smaller budgets give more, smaller files (mini builds)"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_array_mns_form, value_name, "form")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_array_mns_form, usage,
    "the form the generated arrays are compiled in\n"
    "* binary: the data reader writes their ints as binary files, which the assembler includes whole "
    "(default)\n"
    "* text: as C++ arrays of ints, readable in the build tree\n"
    "* binary is for ELF targets (Linux, Android); text builds for any target\n"
    "* takes effect when the data reader runs: a build from nothing, or -f"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_time_mns_compiles, value_name, "file")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_time_mns_compiles, usage,
    "append \"<seconds> <peak RSS KB> <source>\" to file per compile\n"
    "* covers matchable, the data reader and the libraries\n"
    "* turning it on or off for a kept build (-r) compiles everything again; changing the file does "
    "not"
)



namespace
{
    BakeOption::Type named(std::string const & name)
    {
        BakeOption::Type const by_long_name = BakeOption::from_string(name);
        if (!by_long_name.is_nil())
            return by_long_name;
        for (BakeOption::Type const & option : BakeOption::variants())
            if (!option.as_letter().empty() && option.as_letter() == name)
                return option;
        return BakeOption::nil;
    }


    bool at_least_1(std::string const & number)
    {
        return !number.empty() && std::all_of(number.begin(), number.end(), ::isdigit) &&
               number.find_first_not_of('0') != std::string::npos;
    }


    std::filesystem::path as_given(std::string const & path)
    {
        return std::filesystem::absolute(path).lexically_normal();
    }
}


int driver::take_bake_option(int argc, char ** argv, int & i, BakeOptions & options)
{
    std::string const argument{argv[i]};
    std::size_t const equals = argument.rfind("--", 0) == 0 ? argument.find('=') : std::string::npos;
    BakeOption::Type const option = named(argument.substr(0, equals));
    bool const with_value = !option.as_value_name().empty();
    int const taken = with_value && equals == std::string::npos ? 2 : 1;
    if (option.is_nil() || (!with_value && equals != std::string::npos) || i + taken > argc)
        return 0;

    std::string const value =
        !with_value ? "" : equals == std::string::npos ? argv[i + 1] : argument.substr(equals + 1);
    Bake & bake = options.bake;
    std::string problem;
    auto const whole_number = [&](std::string & number) {
        if (at_least_1(value))
            number = value;
        else
            problem = option.as_string() + " must be a whole number of at least 1";
    };
    bool for_a_library{true};
    option.match_strict({
        {BakeOption::_mns__mns_fill::grab(), [&]() {
            for_a_library = false;
            if (std::filesystem::is_directory(value))
                options.fill = as_given(value);
            else
                problem = "--fill must name a folder that holds data: no folder at " + value;
        }},
        {BakeOption::_mns__mns_base::grab(), [&]() {
            if (std::filesystem::is_regular_file(value))
                bake.base = as_given(value);
            else
                problem = "--base must name a base's file: no file at " + value;
            options.asked = true;
        }},
        {BakeOption::_mns__mns_incremental::grab(), [&]() { options.asked = bake.incremental = true; }},
        {BakeOption::_mns__mns_fresh_mns_data::grab(), [&]() {
            options.asked = bake.incremental = bake.fresh_data = true;
        }},
        {BakeOption::_mns__mns_build_mns_dir::grab(), [&]() { bake.build_dir = as_given(value); }},
        {BakeOption::_mns__mns_install_mns_dir::grab(), [&]() { bake.install_dir = as_given(value); }},
        {BakeOption::_mns__mns_tests::grab(), [&]() { bake.tests = as_given(value); }},
        {BakeOption::_mns__mns_jobs::grab(), [&]() { whole_number(bake.jobs); }},
        {BakeOption::_mns__mns_system_mns_compiler::grab(), [&]() { bake.system_compiler = true; }},
        {BakeOption::_mns__mns_debug::grab(), [&]() { bake.debug = true; }},
        {BakeOption::_mns__mns_export::grab(), [&]() { bake.export_all = true; }},
        {BakeOption::_mns__mns_linker::grab(), [&]() { bake.linker = value; }},
        {BakeOption::_mns__mns_leaf_mns_budget::grab(), [&]() { whole_number(bake.leaf_budget); }},
        {BakeOption::_mns__mns_array_mns_budget::grab(), [&]() { whole_number(bake.array_budget); }},
        {BakeOption::_mns__mns_array_mns_form::grab(), [&]() {
            if (value == "binary" || value == "text")
                bake.array_form = value;
            else
                problem = "--array-form must be binary or text";
        }},
        {BakeOption::_mns__mns_time_mns_compiles::grab(), [&]() { bake.time_compiles = as_given(value); }},
    });
    if (options.first.empty() && for_a_library)
        options.first = option.as_string();
    if (options.problem.empty())
        options.problem = problem;
    i += taken;
    return taken;
}


std::string driver::check(BakeOptions const & options)
{
    if (!options.asked)
        return options.first.empty() ? "" : options.first + " is for building a library: --base=<file>, "
                                                            "-r, or -f asks for one";
    if (!options.bake.base.empty() && options.bake.incremental)
        return "--base is for a build from nothing: -r and -f go on with the base their build directory "
               "keeps";
    if (options.bake.build_dir.empty() || options.bake.install_dir.empty())
        return "building a library needs --build-dir and --install-dir";
    return {};
}


void driver::print_bake_usage(std::ostream & out)
{
    out << "options that work on the root this program lies in, and exit: --fill fills its data, and\n"
        << "--base, -r, or -f builds a library from it; a value follows its option after =, or after a\n"
        << "letter as the next argument:\n";
    for (BakeOption::Type const & option : BakeOption::variants())
    {
        std::string const value = option.as_value_name().empty() ? "" : "<" + option.as_value_name() + ">";
        std::string flag = option.as_string() + (value.empty() ? "" : "=" + value);
        if (!option.as_letter().empty())
            flag = option.as_letter() + (value.empty() ? "" : " " + value) + ", " + flag;
        flag.resize(std::max<std::size_t>(flag.size() + 1, 30), ' ');

        // the first line of an option's usage stands beside the option, and each further line is a point
        // under it; a line that is too long goes on in lines of its own, a point's under its first word
        std::string first = "    " + flag;
        std::istringstream lines{option.as_usage()};
        for (std::string line; std::getline(lines, line); first = std::string(36, ' '))
        {
            std::string const rest(first.size() + (line[0] == '*' ? 2 : 0), ' ');
            std::string printed = first;
            std::size_t begin = first.size();
            std::istringstream words{line};
            for (std::string word; words >> word; printed += word + " ")
                if (printed.size() + word.size() > 100 && printed.size() > begin)
                {
                    out << printed.substr(0, printed.size() - 1) << "\n";
                    printed = rest;
                    begin = rest.size();
                }
            out << printed.substr(0, printed.size() - 1) << "\n";
        }
    }
}
