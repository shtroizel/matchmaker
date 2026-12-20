#include <iostream>
#include <string>
#include <vector>

#include <unistd.h>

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
        << "    with no option it starts the first of these that can run:\n"
#ifdef MM_FLTK
        << "        the window, when a display answers\n"
#endif
#ifdef MM_NCURSES
        << "        the terminal windows, when a terminal is attached\n"
#endif
        << "        the shell, reading commands from stdin\n"
        << "    -c <command>    run a shell command and exit (repeat to run several)\n"
        << "    -s              start in the shell, reading commands from stdin\n"
#ifdef MM_NCURSES
        << "                    (on a terminal, :curses and $ switch to the terminal windows and back)\n"
#endif
        << "    -n              leave timing out of shell output\n"
        << "    -l <library>    load a matchmaker library at startup\n"
#ifdef MM_NCURSES
        << "    --tui-only      the terminal windows and the shell, without the window\n"
#endif
        << "    --shell-only    the shell alone\n"
        << "    -h              print this message" << std::endl;
#ifdef MM_FLTK
    out << "FLTK's options, for the window:\n" << Fl::help << std::endl;
#endif
}


// the shell on stdin; on a terminal, with the terminal windows in the run, :curses goes to them
static void shell_first(bool curses)
{
    if (completable_shell({}, options.show_timing, curses))
        return;
#ifdef MM_NCURSES
    if (curses)
        run_curses(options.show_timing, options.borders);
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

    [[maybe_unused]] bool const terminal = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#ifdef MM_NCURSES
    bool const curses = terminal && !options.shell_only;
#else
    bool const curses = false;
#endif

    int ret{0};
    if (!options.commands.empty())
    {
        completable_shell(options.commands, options.show_timing, false);
    }
    else if (options.tui_only)
    {
#ifdef MM_NCURSES
        if (!terminal)
        {
            std::cerr << "--tui-only needs a terminal: stdin and stdout are not one" << std::endl;
            ret = 1;
        }
        else if (options.shell)
        {
            shell_first(true);
        }
        else
        {
            run_curses(options.show_timing, options.borders);
        }
#else
        std::cerr << "--tui-only: this matchmaker has no terminal windows, built with -Dncurses=OFF"
                  << std::endl;
        ret = 1;
#endif
    }
    else if (options.shell || options.shell_only)
    {
        shell_first(curses);
    }
#ifdef MM_FLTK
    else if (display_answers())
    {
        ret = run_window(argc, argv);
    }
#endif
#ifdef MM_NCURSES
    else if (curses)
    {
        run_curses(options.show_timing, options.borders);
    }
#endif
    else
    {
        shell_first(false);
    }

    matchmaker::unset_library();
    return ret;
}
