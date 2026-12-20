// gui_check <libmatchmaker.so>
// Checks that the window follows its library: what it holds of a base is built when a library loads,
// dropped when it unloads, and built the same at the next load; and that a key after '\' is typed
// into the search. Needs a display; the window is built and never shown.
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <FL/Fl.H>

#include "BookViewer.h"
#include "Data.h"
#include "LocationViewer.h"
#include "MainWindow.h"
#include "Settings.h"
#include "TermViewer.h"
#include "Viewer.h"
#include "matchmaker.h"



static int problems = 0;


static void check(bool ok, std::string const & what)
{
    if (!ok)
    {
        ++problems;
        std::cout << "problem: " << what << std::endl;
    }
}


// what the window holds of a base
struct Held
{
    std::vector<std::vector<std::pair<int, std::string>>> chapters; // in each sorting order
    std::vector<size_t> colors;                                      // each viewer's term colors
    TermStack terms;
    std::vector<int> completion;
    int locations{0};

    bool operator==(Held const & o) const
    {
        auto same_terms = [](TermStack const & a, TermStack const & b)
        {
            if (a.size() != b.size())
                return false;
            for (size_t i = 0; i < a.size(); ++i)
                if (a[i].selected_term != b[i].selected_term)
                    return false;
            return true;
        };
        return chapters == o.chapters && colors == o.colors && same_terms(terms, o.terms)
                && completion == o.completion && locations == o.locations;
    }
};


static Held held()
{
    Held h;
    BookViewer * bv = Data::nil.as_book_viewer();
    SortingOrder::Type const kept = bv->sorting_order();
    for (auto so : SortingOrder::variants())
    {
        bv->set_sorting_order(so);
        h.chapters.push_back(bv->chapters());
    }
    bv->set_sorting_order(kept);

    for (auto v : Viewer::variants())
        h.colors.push_back(ColorSettings::nil.as_term_colors().at(v).size());

    h.terms = Data::nil.as_term_stack();
    h.completion = Data::nil.as_completion_stack().top().standard_completion;
    h.locations = Data::nil.as_location_viewer()->count();
    return h;
}


// the term viewer takes a key, as from the keyboard
static void press(int key, std::string const & text)
{
    static std::string pressed;
    pressed = text;
    Fl::e_keysym = key;
    Fl::e_text = pressed.data();
    Fl::e_length = (int) pressed.size();
    static_cast<Fl_Widget *>(Data::nil.as_term_viewer())->handle(FL_KEYBOARD);
}


static std::string const & search()
{
    return Data::nil.as_completion_stack().top().prefix;
}


static void check_empty(Held const & h, std::string const & when)
{
    for (auto const & order : h.chapters)
        check(order.empty(), when + ": no chapter in any order");
    for (size_t size : h.colors)
        check(0 == size, when + ": no term color");
    check(1 == h.terms.size() && -1 == h.terms.back().selected_term, when + ": the term stack's root");
    check(h.completion.empty(), when + ": no completion");
    check(0 == h.locations, when + ": no location");
}


static void check_loaded(Held const & h, std::string const & when)
{
    for (auto const & order : h.chapters)
        check((int) order.size() == matchmaker::chapter_count(0), when + ": every chapter in each order");
    for (size_t size : h.colors)
        check((int) size == matchmaker::count(), when + ": a color for each term");
    check(1 == h.terms.size() && -1 == h.terms.back().selected_term, when + ": the term stack's root");
    check(!h.completion.empty(), when + ": the words of the book complete");
}


int main(int argc, char ** argv)
{
    if (argc != 2)
    {
        std::cerr << "usage: gui_check <libmatchmaker.so>" << std::endl;
        return 2;
    }

    Data::watch_library_state();
    matchmaker::publish_library_state();
    MainWindow window{1111, 777, "gui_check"};
    check_empty(held(), "with no library");

    char const * error = matchmaker::set_library(argv[1]);
    check(nullptr == error, std::string{"the library loads: "} + (nullptr == error ? "" : error));
    Held const first = held();
    check_loaded(first, "loaded");

    int located{-1};
    for (int term : first.completion)
    {
        int const * books{nullptr};
        int const * chapters{nullptr};
        int const * paragraphs{nullptr};
        int const * words{nullptr};
        int count{0};
        matchmaker::locations(term, &books, &chapters, &paragraphs, &words, &count);
        if (count > 0)
        {
            located = term;
            break;
        }
    }
    check(-1 != located, "a word of the book has locations");
    if (-1 != located)
    {
        Data::term_clicked(located, Viewer::BookViewer::grab());
        check(2 == Data::nil.as_term_stack().size(), "a click selects a term");
        check(Data::nil.as_location_viewer()->count() > 0, "the location viewer shows its locations");
    }

    auto const no_bang = []() { return std::string::npos == search().find('!'); };
    press(FL_Escape, "\033");
    press('!', "!");
    press('a', "a");
    check(search().empty(), "'!' starts the go-to mode, which takes no letter");
    press(FL_Escape, "\033");
    press('\\', "\\");
    press(FL_Shift_L, "");
    press('1', "!");
    check(search() == "!", "'\\' then '!' types '!', with Shift pressed between them");
    press(FL_Escape, "\033");
    press('\\', "\\");
    press('\\', "\\");
    press('!', "!");
    press('a', "a");
    check(no_bang(), "'\\' then '\\' leaves no '\\' waiting");
    press(FL_Escape, "\033");
    press(FL_Escape, "\033");
    press('\\', "\\");
    press(FL_Up, "");
    press('!', "!");
    press('a', "a");
    check(no_bang(), "a key that types nothing drops the '\\' before it");
    press(FL_Escape, "\033");
    press(FL_Escape, "\033");

    matchmaker::unset_library();
    matchmaker::publish_library_state();
    check_empty(held(), "unloaded");

    error = matchmaker::set_library(argv[1]);
    check(nullptr == error, "the library loads again");
    check(held() == first, "loaded again: as at the first load");

    matchmaker::unset_library();
    std::cout << problems << " problems" << std::endl;
    return 0 == problems ? 0 : 1;
}
