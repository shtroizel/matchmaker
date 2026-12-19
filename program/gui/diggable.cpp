#include <iostream>

#include <deque>
#include <filesystem>
#include <string>

#include <FL/Fl.H>
#include <FL/Fl_Shared_Image.H>

#include <MainWindow.h>
#include <matchmaker.h>
#include <Data.h>
#include <Settings.h>
#include <Viewer.h>



static std::string library;


// takes -l <library> from the command line, leaving the rest to FLTK
static int take_library(int argc, char ** argv, int & i)
{
    if (std::string{argv[i]} != "-l" || i + 1 >= argc)
        return 0;
    library = argv[i + 1];
    i += 2;
    return 2;
}



int main(int argc, char **argv)
{
    int i{0};
    if (Fl::args(argc, argv, i, take_library) < argc)
    {
        std::cerr << "usage: diggable [-l <library>] [FLTK options]\n"
                  << "    -l <library>    load a matchmaker library at startup\n"
                  << Fl::help << std::endl;
        return 1;
    }

    if (!library.empty())
    {
        char const * error = matchmaker::set_library(library.c_str());
        if (nullptr != error)
        {
            std::cerr << "failed to load " << library << ": " << error << std::endl;
            return 1;
        }
    }

    fl_register_images();

    // completions hold the words of the book alone
    {
        CompletionStack & cs = Data::nil.as_mutable_completion_stack();
        cs.filter().direction = filter_direction::inclusive::grab();
        cs.filter().attributes.set(word_attribute::used_spc_in_spc_Crumbs::grab());
        cs.clear_all();
    }

    // initialize term colors for each view
    {
        matchable::MatchBox<Viewer::Type, std::vector<Fl_Color>> & term_colors =
                ColorSettings::nil.as_mutable_term_colors();

        for (auto v : Viewer::variants())
        {
            std::vector<Fl_Color> & tc = term_colors.mut_at(v);
            tc.reserve(matchmaker::count());
            for (int i = 0; i < matchmaker::count(); ++i)
                tc.push_back(v.as_foreground_color());
        }
    }

    // initialize word stack which has a min size of 1
    // this invisible root element is never deleted
    TermStack & ts = Data::nil.as_mutable_term_stack();
    if (ts.size() > 0)
    {
        std::cout << "main() --> expected empty term stack! clearing..." << std::endl;
        ts.clear();
    }
    ts.push_back({ -1, 0, 0, 0 });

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
    MainWindow * window = new MainWindow(1111, 777, "dig deeper");
    window->show(argc, argv);
    window->make_current();
    return Fl::run();
}
