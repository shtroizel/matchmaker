#include "AboutWindow.h"

#include <algorithm>

#include <ncurses.h>

#include "Layer.h"



void AboutWindow::show(bases::Base const & base)
{
    name = base.name;
    lines = bases::about_lines(base);
    first = 0;
    mark_dirty();
}


void AboutWindow::show_nothing()
{
    name.clear();
    lines.clear();
    first = 0;
    mark_dirty();
}


std::string AboutWindow::title()
{
    return name.empty() ? "about" : "about " + name;
}


void AboutWindow::resize_hook()
{
    y = 3 + (root_y - 3) / 3;
    x = 0;

    height = root_y - y;
    width = root_x;
}


void AboutWindow::draw_hook()
{
    int const columns = width - 2;
    std::vector<std::string> const all = rows();

    for (int row = 0; row < height - 2; ++row)
    {
        std::string const text = first + row < (int) all.size() ? all[first + row] : std::string{};
        mvwaddnstr(w, row + 1, 1, text.c_str(), columns);
        for (int column = (int) text.size(); column < columns; ++column)
            mvwaddch(w, row + 1, column + 1, ' ');
    }
}


Layer::Type AboutWindow::layer() const
{
    return Layer::Bottom::grab();
}


void AboutWindow::on_KEY_UP()
{
    scroll_to(first - 1);
}


void AboutWindow::on_KEY_DOWN()
{
    scroll_to(first + 1);
}


void AboutWindow::on_PAGE_UP()
{
    scroll_to(first - (height - 3)); // 2 for borders, 1 for context
}


void AboutWindow::on_PAGE_DOWN()
{
    scroll_to(first + (height - 3)); // 2 for borders, 1 for context
}


void AboutWindow::on_HOME()
{
    scroll_to(0);
}


void AboutWindow::on_END()
{
    scroll_to((int) rows().size());
}


std::vector<std::string> AboutWindow::rows() const
{
    std::size_t const columns = std::max(1, width - 2);

    std::vector<std::string> all;
    for (std::string const & line : lines)
    {
        all.push_back(line.substr(0, columns));
        for (std::size_t from = columns; from < line.size(); from += columns)
            all.push_back(line.substr(from, columns));
    }
    return all;
}


void AboutWindow::scroll_to(int row)
{
    first = std::max(0, std::min(row, (int) rows().size() - (height - 2)));
    mark_dirty();
}
