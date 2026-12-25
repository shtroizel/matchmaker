#pragma once

#include "AbstractWindow.h"

#include <string>
#include <vector>

#include "bases.h"

class AboutWindow;



/**
 * BasesWindow lists the bases of the program's root, one line each as the shell's :bases prints them,
 * with the base selected in its first row. Return opens that base and writes it as the base chosen last.
 * The window given shows the about of the base selected
 */
class BasesWindow : public AbstractWindow
{
public:
    explicit BasesWindow(AboutWindow &);
    ~BasesWindow() override;

private:
    // resolved dependencies
    std::string title() final;
    void resize_hook() final;
    void draw_hook() final;
    Layer::Type layer() const final;

    // options
    void post_resize_hook() final;
    void on_RETURN() final;
    void on_KEY_UP() final;
    void on_KEY_DOWN() final;

    // reads the root's bases anew
    void fill();

    void select(int base);

    void show_about();

    AboutWindow & about_win;
    std::vector<bases::Base> found;
    std::vector<std::string> lines;
    int selected{0};

    // why the base Return was pressed on is not open, shown until the selection is moved
    std::string said;
};
