#pragma once

#include "AbstractWindow.h"

#include <string>
#include <vector>

#include "bases.h"



/**
 * AboutWindow holds the whole about of one base under the list of the bases, a line longer than the
 * window going on in the next row. As the active window it scrolls
 */
class AboutWindow : public AbstractWindow
{
public:
    // shows the base's about from its first row
    void show(bases::Base const & base);

    // shows nothing, as for a root with no base
    void show_nothing();

private:
    // resolved dependencies
    std::string title() final;
    void resize_hook() final;
    void draw_hook() final;
    Layer::Type layer() const final;

    // options
    void on_KEY_UP() final;
    void on_KEY_DOWN() final;
    void on_PAGE_UP() final;
    void on_PAGE_DOWN() final;
    void on_HOME() final;
    void on_END() final;

    // the lines as the rows of the window
    std::vector<std::string> rows() const;

    // makes the row given the first one shown, or the nearest one that leaves no row of the window unused
    void scroll_to(int row);

    std::string name;
    std::vector<std::string> lines;
    int first{0};
};
