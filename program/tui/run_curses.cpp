#include "run_curses.h"

#include <memory>

#include <ncurses.h>

#include "CompletionTabAgent.h"
#include "Settings.h"
#include "IndicatorWindow.h"
#include "MatchmakerTab.h"
#include "MatchmakerTabAgent.h"
#include "TabDescriptionWindow.h"
#include "SettingsTabAgent.h"
#include "key_codes.h"
#include "matchmaker.h"
#include "MatchmakerState.h"



namespace
{
    // the terminal windows, kept while another interface runs
    struct Terminal
    {
        std::shared_ptr<TabDescriptionWindow> tab_desc_win{std::make_shared<TabDescriptionWindow>()};
        std::shared_ptr<IndicatorWindow> indicator_win{std::make_shared<IndicatorWindow>()};
        CompletionTabAgent cta{tab_desc_win, indicator_win};
        SettingsTabAgent sta{tab_desc_win, indicator_win};
        MatchmakerTabAgent mta{tab_desc_win, indicator_win};

        // differences to root_y and root_x indicate window resize
        int root_y{0};
        int root_x{0};

        bool escaped{false};

        // a library was opened while another interface had the terminal, and is open still
        bool opened_aside{false};
    };
}

static std::unique_ptr<Terminal> terminal;


static Interface::Type set_aside(Interface::Type next)
{
    def_prog_mode();
    endwin();
    return next;
}



Interface::Type run_curses(bool borders)
{
    if (nullptr == terminal)
    {
        if (!borders)
            EnablednessSetting::Borders::grab().set_enabledness(Enabledness::Disabled::grab());

        initscr();
        noecho();
        curs_set(FALSE);

        terminal = std::make_unique<Terminal>();
        Terminal & t = *terminal;
        getmaxyx(stdscr, t.root_y, t.root_x);

        t.cta()->set_left_neighbor(t.sta()->as_handle());
        t.sta()->set_right_neighbor(t.cta()->as_handle());
        t.mta()->set_right_neighbor(t.sta()->as_handle());
        t.sta()->set_left_neighbor(t.mta()->as_handle());
        if (MatchmakerState::Instance::grab().as_state() == LibraryState::Loaded::grab())
            AbstractTab::set_active_tab(t.cta()->as_handle());
        else
            AbstractTab::set_active_tab(t.mta()->as_handle());

        // a library opened shows the completion tab: at once, or once the terminal windows are back when
        // another interface has the terminal, since a window drawn then would take it from that one
        MatchmakerState::Instance::grab().add_state_observer(
            "show completion",
            []()
            {
                bool const loaded =
                    MatchmakerState::Instance::grab().as_state() == LibraryState::Loaded::grab();
                if (isendwin())
                    terminal->opened_aside = loaded;
                else if (loaded)
                    AbstractTab::set_active_tab(terminal->cta()->as_handle());
            }
        );
    }
    else
    {
        reset_prog_mode();
        if (terminal->opened_aside)
            AbstractTab::set_active_tab(terminal->cta()->as_handle());
        terminal->opened_aside = false;
    }

    Terminal & t = *terminal;
    bool resized_draw{true};
    int ch{0};
    AbstractTab * active_tab{nullptr};

    while (true)
    {
        if (AbstractTab::get_active_tab().is_nil()) // should be impossible
            break;

        active_tab = AbstractTab::get_active_tab().as_AbstractTab();
        if (nullptr == active_tab) // should be impossible
            break;

        // *** terminal resized? *************
        int const prev_root_y = t.root_y;
        int const prev_root_x = t.root_x;
        getmaxyx(stdscr, t.root_y, t.root_x);
        if (t.root_y != prev_root_y || t.root_x != prev_root_x)
        {
            active_tab->resize();
            resized_draw = true;
        }
        // ***********************************

        active_tab->draw(resized_draw);
        resized_draw = false;

        // a window is needed for keyboard input
        // tab_desc_win is on all tabs and is always enabled so it is the chosen one
        ch = wgetch(t.tab_desc_win->get_WINDOW());

        bool const after_escape = t.escaped;
        t.escaped = false;

        if (after_escape && ch > 31 && ch < 127)
        {
            active_tab->on_escaped_KEY(ch);
        }
        else if (ch == '\\')
        {
            t.escaped = true;
        }
        else if (ch == KEY_F(2) || ch == '$' || ch == '~' || ch == '`')
        {
            if (Interface::Shell::grab().as_reachable())
                return set_aside(Interface::Shell::grab());
        }
        else if (ch == KEY_F(4))
        {
            if (Interface::Books::grab().as_reachable())
                return set_aside(Interface::Books::grab());
        }
        else if (ch == ESC)
        {
            nodelay(t.tab_desc_win->get_WINDOW(), true);
            ch = wgetch(t.tab_desc_win->get_WINDOW());
            nodelay(t.tab_desc_win->get_WINDOW(), false);

            if (ch == ERR)
                break;
        }
        else
        {
            active_tab->on_KEY(ch);
        }
    }

    endwin();
    return Interface::nil;
}


void end_curses()
{
    terminal.reset();
}
