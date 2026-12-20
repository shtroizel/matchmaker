#pragma once

#include "AbstractWindow.h"



/**
 * The CompletionHelpWindow provides help on window usage within the "completion" tab
 */
class CompletionHelpWindow : public AbstractWindow
{
    using AbstractWindow::AbstractWindow;

    std::string title() final;
    void resize_hook() final;
    void draw_hook() final;
    Layer::Type layer() const final;
};
