#include <algorithm>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include <unistd.h>

#include "Setting.h"
#include "bake_options.h"
#include "bases.h"
#include "fill.h"
#include "completable_shell.h"
#include "matchable/matchable.h"
#include "matchmaker.h"
#include "root.h"
#include "test.h"

#ifdef MM_NCURSES
    #include "run_curses.h"
#endif

#ifdef MM_FLTK
    #include <FL/Fl.H>
    #include "window.h"
#endif



struct Options
{
    std::vector<std::string> commands;
    std::string base;
    std::string problem;
    bool shell{false};
    bool show_timing{true};
    bool borders{true};
    bool tui_only{false};
    bool shell_only{false};
    bool help{false};
};

static Options options;
static driver::BakeOptions bake_options;


// the program's options in the order of its usage, each with the name of the value that follows it, if it
// takes one, and its line in the usage, if it has one
PROPERTYx2_MATCHABLE(
    std::string, value_name,
    std::string, usage,
    Option,
    _mns_c,
    _mns_s,
    _mns_n,
    _mns_l,
    _mns__mns_tui_mns_only,
    _mns__mns_shell_mns_only,
    _mns_h,
    borders_disabled
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Option, _mns_c, value_name, "command")
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Option, _mns_c, usage, "run a shell command and exit (repeat to run several)"
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Option, _mns_s, usage, "start in the shell, reading commands from stdin")
MATCHABLE_VARIANT_PROPERTY_VALUE(Option, _mns_n, usage, "leave timing out of shell output")
MATCHABLE_VARIANT_PROPERTY_VALUE(Option, _mns_l, value_name, "base")
MATCHABLE_VARIANT_PROPERTY_VALUE(Option, _mns_l, usage, "open a base of the root for this start")
#ifdef MM_NCURSES
MATCHABLE_VARIANT_PROPERTY_VALUE(
    Option, _mns__mns_tui_mns_only, usage, "the terminal windows and the shell, without the window"
)
#endif
MATCHABLE_VARIANT_PROPERTY_VALUE(Option, _mns__mns_shell_mns_only, usage, "the shell alone")
MATCHABLE_VARIANT_PROPERTY_VALUE(Option, _mns_h, usage, "print this message")


// takes one of the program's options at argv[i], or one of a bake's, leaving the rest to FLTK
static int take_option(int argc, char ** argv, int & i)
{
    Option::Type const option = Option::from_string(argv[i]);
    if (option.is_nil())
        return driver::take_bake_option(argc, argv, i, bake_options);

    int const taken = option.as_value_name().empty() ? 1 : 2;
    if (i + taken > argc)
        return 0;

    std::string const value{argv[i + taken - 1]};
    option.match_strict({
        {Option::_mns_c::grab(), [&]() { options.commands.push_back(value); }},
        {Option::_mns_s::grab(), [&]() { options.shell = true; }},
        {Option::_mns_n::grab(), [&]() { options.show_timing = false; }},
        {Option::_mns_l::grab(), [&]() {
            options.base = value;
            if (!bases::names_a_base(value))
                options.problem = "-l takes the name of a base, a folder of <root>/bases: " + value +
                                  " is no name";
        }},
        {Option::_mns__mns_tui_mns_only::grab(), [&]() { options.tui_only = true; }},
        {Option::_mns__mns_shell_mns_only::grab(), [&]() { options.shell_only = true; }},
        {Option::_mns_h::grab(), [&]() { options.help = true; }},
        {Option::borders_disabled::grab(), [&]() { options.borders = false; }},
    });
    i += taken;
    return taken;
}


// with a refusal the usage leaves the options of a library's build to -h, so the refusal stays in sight
static void print_usage(std::ostream & out, bool whole)
{
    out << "usage: matchmaker [options] [borders_disabled]\n"
        << "    with no option it starts the interface open at its last exit, when that can run,\n"
        << "    or else the first of these that can run:\n"
#ifdef MM_FLTK
        << "        the window, when a display answers\n"
#endif
#ifdef MM_NCURSES
        << "        the terminal windows, when a terminal is attached\n"
#endif
        << "        the shell, reading commands from stdin\n";
    for (Option::Type const & option : Option::variants())
    {
        if (option.as_usage().empty())
            continue;

        std::string flag = option.as_string();
        if (!option.as_value_name().empty())
            flag += " <" + option.as_value_name() + ">";
        flag.resize(std::max<std::size_t>(flag.size() + 1, 16), ' ');
        out << "    " << flag << option.as_usage() << "\n";
    }
    out << "keys to switch, and the shell's commands, each when its interface can run:\n"
        << "    F2, $           the shell\n"
#ifdef MM_NCURSES
        << "    F3, :go words   the terminal windows\n"
#endif
#ifdef MM_FLTK
        << "    F4, :go books   the window\n"
#endif
        ;
    if (whole)
        driver::print_bake_usage(out);
    else
        out << "-h lists the options that fill the root's data, run its tests and build a library\n";
    out << std::flush;
#ifdef MM_FLTK
    out << "FLTK's options, for the window:\n" << Fl::help << std::endl;
#endif
}


int main(int argc, char ** argv)
{
    if (program_root().empty())
    {
        std::cerr << "this program lies in no root, the folder above the bin it is started from, and it "
                  << "starts in a root alone: build_and_install.py builds the program into a root"
                  << std::endl;
        return 1;
    }
    int i{0};
#ifdef MM_FLTK
    bool const read = Fl::args(argc, argv, i, take_option) == argc;
#else
    i = 1;
    while (i < argc && take_option(argc, argv, i) > 0)
        ;
    bool const read = i == argc;
#endif
    if (!read || (options.tui_only && options.shell_only))
    {
        if (!read)
            std::cerr << "invalid argument: " << argv[i] << std::endl;
        else
            std::cerr << "--tui-only and --shell-only together: choose one" << std::endl;
        print_usage(std::cerr, false);
        return 1;
    }
    std::string const & problem = options.problem.empty() ? bake_options.problem : options.problem;
    if (!problem.empty())
    {
        std::cerr << problem << std::endl;
        return 1;
    }
    if (options.help)
    {
        print_usage(std::cout, true);
        return 0;
    }
    std::string const bake_problem = driver::check(bake_options);
    if (!bake_problem.empty())
    {
        std::cerr << bake_problem << std::endl;
        return 1;
    }
    if (!bake_options.fill.empty())
    {
        int const filled = driver::fill(bake_options.fill);
        if (filled != 0 || !(bake_options.asked || bake_options.test || bake_options.list_tests))
            return filled;
    }
    if (bake_options.list_tests)
        return driver::list_tests();
    if (bake_options.test)
        return driver::test(bake_options.test_which, bake_options.bake.jobs);
    if (bake_options.asked)
        return driver::bake(bake_options.bake);

#ifdef MM_FLTK
    prepare_window();
#endif

    // -l names the base of this start, and a start that names none opens the one chosen last. One named
    // that doesn't open ends the start; one chosen that doesn't leaves nothing open, a start as the first
    std::string const base = options.base.empty() ? bases::chosen() : options.base;
    std::string const not_open = base.empty() ? "" : bases::open(base);
    if (!not_open.empty() && !options.base.empty())
    {
        std::cerr << not_open << std::endl;
        return 1;
    }
    if (!not_open.empty())
        std::cerr << "the base chosen last is not open: " << not_open << std::endl;
    if (base.empty() || !not_open.empty())
        matchmaker::publish_library_state();

    if (!options.commands.empty())
    {
        completable_shell(options.commands, options.show_timing);
        matchmaker::unset_library();
        return 0;
    }

    bool const terminal = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
    Interface::Shell::grab().set_reachable(terminal);
#ifdef MM_NCURSES
    Interface::Words::grab().set_reachable(terminal && !options.shell_only);
#endif
#ifdef MM_FLTK
    Interface::Books::grab().set_reachable(!options.tui_only && !options.shell_only && display_answers());
#endif

    load_settings();
    Interface::Type const saved = Interface::from_string(Setting::cur_interface::grab().as_value());

    Interface::Type next = Interface::Shell::grab();
    if (options.tui_only)
    {
        if (!Interface::Words::grab().as_reachable())
        {
#ifdef MM_NCURSES
            std::cerr << "--tui-only needs a terminal: stdin and stdout are not one" << std::endl;
#else
            std::cerr << "--tui-only: this matchmaker has no terminal windows, built with -Dncurses=OFF"
                      << std::endl;
#endif
            matchmaker::unset_library();
            return 1;
        }
        next = options.shell ? Interface::Shell::grab() : Interface::Words::grab();
    }
    else if (!options.shell && !options.shell_only)
    {
        for (Interface::Type const & first : {saved, Interface::Books::grab(), Interface::Words::grab()})
            if (first.as_reachable())
            {
                next = first;
                break;
            }
    }

    matchable::MatchBox<Interface::Type, std::function<Interface::Type()>> const run{
        {Interface::Shell::grab(), [&]() { return completable_shell({}, options.show_timing); }},
#ifdef MM_NCURSES
        {Interface::Words::grab(), [&]() { return run_curses(options.borders); }},
#endif
#ifdef MM_FLTK
        {Interface::Books::grab(), [&]() { return run_window(argc, argv); }},
#endif
    };
    while (!next.is_nil())
    {
        if (next.as_reachable())
            Setting::cur_interface::grab().set_value(next.as_string());
        next = run.is_set(next) ? run.at(next)() : Interface::nil;
    }
    save_settings();

#ifdef MM_NCURSES
    end_curses();
#endif
    matchmaker::unset_library();
    return 0;
}
