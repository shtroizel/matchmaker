#include <iostream>
#include <string>
#include <vector>

#include <unistd.h>

#include "Setting.h"
#include "completable_shell.h"
#include "matchmaker.h"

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
    std::string library;
    bool shell{false};
    bool show_timing{true};
    bool borders{true};
    bool tui_only{false};
    bool shell_only{false};
    bool help{false};
};

static Options options;


// takes one of the program's options at argv[i], leaving the rest to FLTK
static int take_option(int argc, char ** argv, int & i)
{
    std::string const arg{argv[i]};
    int taken{1};
    if (arg == "-c" && i + 1 < argc)
    {
        options.commands.push_back(argv[i + 1]);
        taken = 2;
    }
    else if (arg == "-l" && i + 1 < argc)
    {
        options.library = argv[i + 1];
        taken = 2;
    }
    else if (arg == "-s")
    {
        options.shell = true;
    }
    else if (arg == "-n")
    {
        options.show_timing = false;
    }
    else if (arg == "--tui-only")
    {
        options.tui_only = true;
    }
    else if (arg == "--shell-only")
    {
        options.shell_only = true;
    }
    else if (arg == "-h")
    {
        options.help = true;
    }
    else if (arg == "borders_disabled")
    {
        options.borders = false;
    }
    else
    {
        taken = 0;
    }
    i += taken;
    return taken;
}


static void print_usage(std::ostream & out)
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
        << "        the shell, reading commands from stdin\n"
        << "    -c <command>    run a shell command and exit (repeat to run several)\n"
        << "    -s              start in the shell, reading commands from stdin\n"
        << "    -n              leave timing out of shell output\n"
        << "    -l <library>    load a matchmaker library at startup\n"
#ifdef MM_NCURSES
        << "    --tui-only      the terminal windows and the shell, without the window\n"
#endif
        << "    --shell-only    the shell alone\n"
        << "    -h              print this message\n"
        << "keys to switch, and the shell's commands, each when its interface can run:\n"
        << "    F2, $           the shell\n"
#ifdef MM_NCURSES
        << "    F3, :curses     the terminal windows\n"
#endif
#ifdef MM_FLTK
        << "    F4, :window     the window\n"
#endif
        << std::flush;
#ifdef MM_FLTK
    out << "FLTK's options, for the window:\n" << Fl::help << std::endl;
#endif
}


int main(int argc, char ** argv)
{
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
        print_usage(std::cerr);
        return 1;
    }
    if (options.help)
    {
        print_usage(std::cout);
        return 0;
    }

#ifdef MM_FLTK
    prepare_window();
#endif

    if (options.library.empty())
    {
        matchmaker::publish_library_state();
    }
    else
    {
        char const * error = matchmaker::set_library(options.library.c_str());
        if (nullptr != error)
        {
            std::cerr << "failed to load " << options.library << ": " << error << std::endl;
            return 1;
        }
    }

    if (!options.commands.empty())
    {
        completable_shell(options.commands, options.show_timing);
        matchmaker::unset_library();
        return 0;
    }

    bool const terminal = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
    Interface::Shell::grab().set_reachable(terminal);
#ifdef MM_NCURSES
    Interface::TerminalWindows::grab().set_reachable(terminal && !options.shell_only);
#endif
#ifdef MM_FLTK
    Interface::Window::grab().set_reachable(!options.tui_only && !options.shell_only && display_answers());
#endif

    load_settings();
    Interface::Type const saved = Interface::from_string(Setting::cur_interface::grab().as_value());

    Interface::Type next;
    if (options.tui_only)
    {
        if (!Interface::TerminalWindows::grab().as_reachable())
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
        next = options.shell ? Interface::Shell::grab() : Interface::TerminalWindows::grab();
    }
    else if (options.shell || options.shell_only)
    {
        next = Interface::Shell::grab();
    }
    else if (!saved.is_nil() && saved.as_reachable())
    {
        next = saved;
    }
    else if (Interface::Window::grab().as_reachable())
    {
        next = Interface::Window::grab();
    }
    else if (Interface::TerminalWindows::grab().as_reachable())
    {
        next = Interface::TerminalWindows::grab();
    }
    else
    {
        next = Interface::Shell::grab();
    }

    while (!next.is_nil())
    {
        if (next.as_reachable())
            Setting::cur_interface::grab().set_value(next.as_string());
        if (next == Interface::Shell::grab())
            next = completable_shell({}, options.show_timing);
#ifdef MM_NCURSES
        else if (next == Interface::TerminalWindows::grab())
            next = run_curses(options.borders);
#endif
#ifdef MM_FLTK
        else if (next == Interface::Window::grab())
            next = run_window(argc, argv);
#endif
        else
            next = Interface::nil;
    }
    save_settings();

#ifdef MM_NCURSES
    end_curses();
#endif
    matchmaker::unset_library();
    return 0;
}
