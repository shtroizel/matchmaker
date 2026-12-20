#include "window.h"

#include <iostream>

#include <deque>
#include <filesystem>
#include <string>

#include <FL/Fl.H>
#include <FL/Fl_Shared_Image.H>
#include <X11/Xlib.h>

#include <MainWindow.h>
#include <matchmaker.h>
#include <Data.h>
#include <Settings.h>
#include <Viewer.h>



static MainWindow * window{nullptr};
static Interface::Type next;



void prepare_window()
{
    // completions hold the words of the book alone
    word_filter & wf = Data::nil.as_mutable_completion_stack().filter();
    wf.direction = filter_direction::inclusive::grab();
    wf.attributes.set(word_attribute::used_spc_in_spc_Crumbs::grab());

    Data::watch_library_state();
}



bool display_answers()
{
    Display * display = XOpenDisplay(nullptr);
    if (nullptr == display)
        return false;
    XCloseDisplay(display);
    return true;
}



static MainWindow * open_window(int argc, char ** argv)
{
    fl_register_images();

    // images
    {
        std::string image_dir = std::filesystem::path(argv[0]).parent_path();
        image_dir += "/../share/diggable/images";
        image_dir = std::filesystem::weakly_canonical(image_dir);
        // std::cout << "assets_dir: '" << assets_dir << "'" << std::endl;
        Data::nil.set_image_dir(image_dir);
    }

    int font_count = Fl::set_fonts("-*");

    // try to set a font known to work well
    std::vector<std::string> fonts;
    for (int i = 0; i < font_count; i++)
    {
        std::string font_name;
        font_name += Fl::get_font_name((Fl_Font) i);
        std::transform(
            font_name.begin(),
            font_name.end(),
            font_name.begin(),
            [](unsigned char c){ return std::tolower(c); }
        );
        if (font_name.find("mono") != std::string::npos)
        {
            fonts.push_back(font_name);
            // std::cout << "    --> " << font_name << std::endl;
        }
    }
    if (std::find(fonts.begin(), fonts.end(), "noto sans mono") != fonts.end())
        Fl::set_font(4, "noto sans mono");
    else if (std::find(fonts.begin(), fonts.end(), "droid sans mono") != fonts.end())
        Fl::set_font(4, "droid sans mono");
    else if (std::find(fonts.begin(), fonts.end(), "liberation mono") != fonts.end())
        Fl::set_font(4, "liberation mono");
    else if (std::find(fonts.begin(), fonts.end(), "dejavu sans mono") != fonts.end())
        Fl::set_font(4, "dejavu sans mono");
    else if (std::find(fonts.begin(), fonts.end(), "bitstream vera sans mono") != fonts.end())
        Fl::set_font(4, "bitstream vera sans mono");
    else if (std::find(fonts.begin(), fonts.end(), "ubuntu mono") != fonts.end())
        Fl::set_font(4, "ubuntu mono");
    else if (std::find(fonts.begin(), fonts.end(), "mono") != fonts.end())
        Fl::set_font(4, "mono");

    Fl::visual(FL_RGB);
    MainWindow * mw = new MainWindow(1111, 777, "dig deeper");
    mw->show(argc, argv);
    return mw;
}



Interface::Type run_window(int argc, char ** argv)
{
    next = Interface::nil;
    if (nullptr == window)
        window = open_window(argc, argv);
    else
        window->show();
    window->make_current();
    Fl::run();
    return next;
}



void leave_window(Interface::Type to)
{
    if (nullptr == window || !to.as_reachable())
        return;
    next = to;
    window->hide();
}
