#include "BasesWindow.h"

#include <algorithm>

#include <ncurses.h>

#include "AboutWindow.h"
#include "Layer.h"
#include "MatchmakerState.h"
#include "exec_long_task_with_busy_animation.h"
#include "matchmaker.h"



static char const * const state_observer_id{"list the bases"};


BasesWindow::BasesWindow(AboutWindow & aw) : about_win{aw}
{
    // the mark follows a base that another interface opens or closes
    MatchmakerState::Instance::grab().add_state_observer(state_observer_id, [this]() { fill(); });
}


BasesWindow::~BasesWindow()
{
    MatchmakerState::Instance::grab().del_state_observer(state_observer_id);
}


std::string BasesWindow::title()
{
    static std::string const t{"bases"};
    return t;
}


void BasesWindow::resize_hook()
{
    y = 3;
    x = 0;

    height = (root_y - y) / 3;
    width = root_x;
}


void BasesWindow::post_resize_hook()
{
    fill();
}


void BasesWindow::draw_hook()
{
    int const columns = width - 2;
    int const rows = height - 2;

    // what is said takes the last rows, with an empty row above it
    int const said_rows = ((int) said.size() + columns - 1) / columns;
    int const line_rows = said_rows > 0 ? rows - said_rows - 1 : rows;

    for (int row = 0; row < rows; ++row)
    {
        std::string text;
        if (row < line_rows && selected + row < (int) lines.size())
            text = lines[selected + row];
        else if (row >= rows - said_rows)
            text = said.substr((row - (rows - said_rows)) * columns, columns);

        bool const highlighted = row == 0 && is_active() && !found.empty();
        if (highlighted)
            wattron(w, A_REVERSE);
        mvwaddnstr(w, row + 1, 1, text.c_str(), columns);
        if (highlighted)
            wattroff(w, A_REVERSE);

        for (int column = (int) text.size(); column < columns; ++column)
            mvwaddch(w, row + 1, column + 1, ' ');
    }
}


Layer::Type BasesWindow::layer() const
{
    return Layer::Bottom::grab();
}


void BasesWindow::on_RETURN()
{
    if (found.empty())
        return;

    std::string const name = found[selected].name;
    said = bases::open(
        name,
        [this](char const * library)
        {
            // observers draw, so they run after the animation stops
            char const * error{nullptr};
            exec_long_task_with_busy_animation(
                [&]() { error = matchmaker::load_library(library); },
                *this
            );
            matchmaker::publish_library_state();
            return error;
        }
    );
    if (said.empty())
        said = bases::choose(name);
    mark_dirty();
}


void BasesWindow::on_KEY_UP()
{
    select(selected - 1);
}


void BasesWindow::on_KEY_DOWN()
{
    select(selected + 1);
}


void BasesWindow::fill()
{
    found = bases::all();
    lines = bases::lines(found);
    selected = std::max(0, std::min(selected, (int) found.size() - 1));
    show_about();
    mark_dirty();
}


void BasesWindow::select(int base)
{
    selected = std::max(0, std::min(base, (int) found.size() - 1));
    said.clear();
    show_about();
    mark_dirty();
}


void BasesWindow::show_about()
{
    if (found.empty())
        about_win.show_nothing();
    else
        about_win.show(found[selected]);
}
