#include "bake_options.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <ostream>
#include <sstream>

#include "matchable/matchable.h"



// the options of a fill, of the root's tests and of a bake in the order of the usage, each by its long
// name, with its letter when it has one, the name of its value when it takes one, whether it can stand
// without that value, which then follows it after = alone, and its lines in the usage
PROPERTYx4_MATCHABLE(
    std::string, letter,
    std::string, value_name,
    bool, value_optional,
    std::string, usage,
    BakeOption,
    _mns__mns_fill,
    _mns__mns_bake,
    _mns__mns_incremental,
    _mns__mns_fresh_mns_data,
    _mns__mns_test,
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
    "their archives, and the basespecs in its folder basespecs\n"
    "* a file comes in where the root has none of its name, or one with other bytes\n"
    "* a basespec comes in only where the root has none of its name: a basespec in a root is its person's\n"
    "* nothing the root holds is removed, and a name that begins with a dot stays behind\n"
    "* another root's data can be the folder\n"
    "* with a library asked for, the fill comes first; given twice, the later folder is the one\n"
    "* build_and_install.py gives the data of its tree, matchmaker/data_reader/data"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_bake, value_name, "base")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_bake, usage,
    "build a library, a base, from a basespec of the root's data: the file of that name in "
    "<root>/data/basespecs, which lists the datasets and the books the base is built from\n"
    "* alone it builds from nothing: the base's build directory, <root>/bases/<base>/build, is removed "
    "first; it keeps the basespec, which -r and -f go on with\n"
    "* the base is installed into a slot of its folder, <root>/bases/<base>/A or B: the one that "
    "doesn't hold the base as it was baked last, so that one stays as it is\n"
    "* what that slot held is removed first, so a slot holds what its bake installed\n"
    "* the file newest of that folder names the slot once it is whole\n"
    "* a slot holds include and lib, with the basespec beside the library as lib/matchmaker/basespec, and "
    "the file about: the basespec with the SHA-256 of each dataset, the engine's version and commit, the "
    "toolchain and the time of the bake\n"
    "* the engine's source this program carries is written into the build directory's folder source, "
    "read-only, and the build reads it there"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_incremental, letter, "-r")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_incremental, usage,
    "with --bake=<base>, go on with the base's build directory as it stands\n"
    "* compiles what is out of date and links what that changes\n"
    "* the data stays as it was read, and -f reads it again\n"
    "* the leaf table is written again when it is out of date\n"
    "* builds the basespec the build directory keeps, whatever the root's data holds under that name now\n"
    "* installs into the other slot, as every bake does\n"
    "* a build directory that keeps no basespec is built from nothing: --bake=<base> alone\n"
    "* in a root that was moved, --bake=<base> alone comes first: cmake refuses a build directory made "
    "in another place"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_fresh_mns_data, letter, "-f")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_fresh_mns_data, usage,
    "with --bake=<base>, go on with the base's build directory, and read the data again\n"
    "* implies -r\n"
    "* the importers and the data reader run again, the reader built first from what changed in its "
    "sources, and the workspace is written anew\n"
    "* a file that holds what it held keeps its time, so only what changed is compiled again\n"
    "* the earlier workspace is kept until the new one is whole: after a run that ended before that, "
    "the next run goes on from the earlier workspace"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_test, value_name, "which")
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_test, value_optional, true)
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_test, usage,
    "run the root's tests, the ones installed with this program in <root>/tests, and exit with their "
    "result: 0 when every test ran and passed, 1 when one failed, 2 when none failed and some could not "
    "run\n"
    "* --test=<which> runs a part: the tests of a label, or the test of that name, as --tests lists "
    "them\n"
    "* ctest runs them, -j of them at once, and starting them compiles nothing\n"
    "* says a line per test, then how many passed, failed and could not run, and each test that could "
    "not run with what it needs\n"
    "* a test's output is kept in <root>/tests/<test>/log/output until its next run\n"
    "* a test that writes works in a root of its own, <root>/tests/<test>/work, which holds this "
    "program again; that root goes when the run ends, unless the test failed"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_tests, value_name, "dir")
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_tests, value_optional, true)
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_tests, usage,
    "list the root's tests, each with its labels\n"
    "* --tests=<dir> is another thing, for a library: tests to build and run before a build from "
    "nothing, a folder that holds a CMake project\n"
    "* those are built in Release in the build directory's folder test_build, with the system's "
    "compiler\n"
    "* every label of them but mini_build, which is a whole build\n"
    "* build_and_install.py gives the tests of its tree, matchmaker/test, unless it has -s"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_jobs, letter, "-j")
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_jobs, value_name, "n")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_jobs, usage,
    "max jobs, of a library's build or of the root's tests (default: the processor count)"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(BakeOption, _mns__mns_system_mns_compiler, letter, "-S")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    BakeOption, _mns__mns_system_mns_compiler, usage,
    "build with the system's compiler in place of the toolchain that built this program\n"
    "* cmake's choice, which CC and CXX in the environment set\n"
    "* links with gold when installed, unless --linker\n"
    "* without -S the toolchain in <root>/toolchain builds matchable, the data reader and the "
    "libraries with its clang, lld and libc++, and libc++ is linked into each library, so the "
    "base loads into programs built with any compiler\n"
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


    // a basespec is named as its file in <root>/data/basespecs is, and as its base's folder in <root>/bases
    bool names_a_basespec(std::string const & name)
    {
        return !name.empty() && name.front() != '.' && name.find('/') == std::string::npos;
    }
}


int driver::take_bake_option(int argc, char ** argv, int & i, BakeOptions & options)
{
    std::string const argument{argv[i]};
    std::size_t const equals = argument.rfind("--", 0) == 0 ? argument.find('=') : std::string::npos;
    BakeOption::Type const option = named(argument.substr(0, equals));
    bool const with_value = !option.as_value_name().empty();
    bool const valued = with_value && (equals != std::string::npos || !option.as_value_optional());
    int const taken = valued && equals == std::string::npos ? 2 : 1;
    if (option.is_nil() || (!with_value && equals != std::string::npos) || i + taken > argc)
        return 0;

    std::string const value =
        !valued ? "" : equals == std::string::npos ? argv[i + 1] : argument.substr(equals + 1);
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
        {BakeOption::_mns__mns_bake::grab(), [&]() {
            if (names_a_basespec(value))
                bake.base = value;
            else
                problem = "--bake takes the name of a basespec, a file of <root>/data/basespecs: " + value +
                          " is no name";
            options.asked = true;
        }},
        {BakeOption::_mns__mns_incremental::grab(), [&]() { bake.incremental = true; }},
        {BakeOption::_mns__mns_fresh_mns_data::grab(), [&]() {
            bake.incremental = bake.fresh_data = true;
        }},
        {BakeOption::_mns__mns_test::grab(), [&]() {
            for_a_library = false;
            options.test = true;
            options.test_which = value;
            if (valued && value.empty())
                problem = "--test= names no part of the tests: a label or a test's name follows the =";
        }},
        {BakeOption::_mns__mns_tests::grab(), [&]() {
            if (valued)
                bake.tests = as_given(value);
            else
                options.list_tests = true;
            for_a_library = valued;
        }},
        {BakeOption::_mns__mns_jobs::grab(), [&]() {
            for_a_library = false;
            options.jobs = true;
            whole_number(bake.jobs);
        }},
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
    if (options.test && options.list_tests)
        return "--test and --tests together: choose one";
    if (options.asked && (options.test || options.list_tests))
        return std::string{options.test ? "--test" : "--tests"} + " and --bake together: the root's tests "
               "and a library's build are each a start of their own";
    if (!options.asked && !options.first.empty())
        return options.first + " is for building a library: --bake=<base> asks for one";
    if (!options.asked && !options.test && options.jobs)
        return "--jobs is for building a library or for the root's tests: --bake=<base> or --test asks for "
               "one";
    return {};
}


void driver::print_bake_usage(std::ostream & out)
{
    out << "options that work on the root this program lies in, and exit: --fill fills its data,\n"
        << "--test runs its tests, and --bake builds a library from its data; a value follows its\n"
        << "option after =, or after a letter as the next argument:\n";
    for (BakeOption::Type const & option : BakeOption::variants())
    {
        std::string const value = option.as_value_name().empty() ? "" : "<" + option.as_value_name() + ">";
        std::string flag = option.as_string() +
            (value.empty() ? "" : option.as_value_optional() ? "[=" + value + "]" : "=" + value);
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
