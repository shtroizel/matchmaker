#include "completable_shell.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <unistd.h>

#include "Interface.h"
#include "bases.h"
#include "matchmaker.h"



// an interface's name for :go, its own in lowercase
static std::string go_name(Interface::Type const & i)
{
    std::string name = i.as_string();
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return std::tolower(c); });
    return name;
}


static Interface::Type interface_named(std::string const & name)
{
    for (Interface::Type const & i : Interface::variants())
        if (i != Interface::Shell::grab() && go_name(i) == name)
            return i;
    return Interface::nil;
}


static void print_go_names()
{
    std::string names;
    for (Interface::Type const & i : Interface::variants())
        if (i != Interface::Shell::grab() && i.as_reachable())
            names += (names.empty() ? "" : ", ") + go_name(i);
    if (names.empty())
        std::cout << ":go has nothing to open in this run" << std::endl;
    else
        std::cout << ":go takes one of: " << names << std::endl;
}


// what a command works with: the line as typed and its words, and whether the shell leaves after it, and
// for which interface
struct Shell
{
    std::string line;
    std::vector<std::string> terms;
    bool show_timing;
    int index_digits;
    bool help{false};
    bool leave{false};
    Interface::Type next;
};


// the width an index is printed in, which follows the terms of the open base
static void set_index_digits(Shell & shell)
{
    shell.index_digits = 0;
    for (int i = 1; i < matchmaker::count(); i *= 10)
        ++shell.index_digits;
}


static void run_complete(Shell & shell)
{
    int completion_start{0};
    int completion_length{0};
    auto start = std::chrono::steady_clock::now();
    matchmaker::complete(shell.line.substr(1).c_str(), &completion_start, &completion_length);
    auto stop = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start);
    std::cout << "completion (" << completion_length << ") :\n";
    for (int i = completion_start; i < completion_start + completion_length; ++i)
        std::cout << "    --> " << matchmaker::at(i, nullptr) << "\n";
    if (shell.show_timing)
        std::cout << "\ncompletion done in " << duration.count() << " nanoseconds" << std::endl;
}


static void run_it(Shell & shell)
{
    if (shell.terms.size() < 3)
        return;

    int start{0}; try { start = std::stoi(shell.terms[1]); } catch (...) { return; }
    int count{0}; try { count = std::stoi(shell.terms[2]); } catch (...) { return; }

    long long const end{(long long) start + count};
    for (int i = std::max(start, 0); i < matchmaker::count() && i < end; ++i)
    {
        auto start = std::chrono::steady_clock::now();
        char const * word = matchmaker::at(i, nullptr);
        auto stop = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start);
        std::cout << "       [" << std::setw(shell.index_digits) << i << "], length["
                    << std::setw(shell.index_digits) << matchmaker::as_longest(i) << "] :  '"
                    << word << "'";
        if (shell.show_timing)
            std::cout << " accessed in " << duration.count() << " nanoseconds";
        std::cout << "\n";
    }
    std::cout << std::flush;
}


static void run_pos(Shell & shell)
{
    bool found{false};
    if (shell.terms.size() < 2)
        return;

    std::cout << "       [";
    int const index = matchmaker::lookup(shell.line.substr(5).c_str(), &found);
    if (index == matchmaker::count())
    {
        std::cout << matchmaker::count() << "], (would be new last word)" << std::endl;
        return;
    }
    auto start = std::chrono::steady_clock::now();
    char const * const * pos{nullptr};
    int8_t const * flagged{nullptr};
    int pos_count{0};
    matchmaker::parts_of_speech(index, &pos, &flagged, &pos_count);
    auto stop = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start);
    std::cout << index << "] :  '" << matchmaker::at(index, nullptr) << "' ";
    if (!found)
        std::cout << "(index if existed) ";
    std::cout << " pos (" << pos_count << "):  ";
    for (int j = 0; j < pos_count; ++j)
        if (flagged[j])
            std::cout << pos[j] << ", ";

    if (pos_count == 0)
        std::cout << "NONE AVAILABLE";

    if (shell.show_timing)
        std::cout << "\n       -------> parts_of_speech() time: "
                  << duration.count() << " nanoseconds";
    std::cout << std::endl;
}


static void run_s(Shell & shell)
{
    bool found{false};
    if (shell.terms.size() < 2)
        return;

    std::cout << "       [";
    auto start = std::chrono::steady_clock::now();
    int const index = matchmaker::lookup(shell.line.substr(3).c_str(), &found);
    if (index == matchmaker::count())
    {
        std::cout << matchmaker::count() << "], (would be new last word)" << std::endl;
        return;
    }
    int const * syn_array{nullptr};
    int syn_array_count{0};
    matchmaker::synonyms(index, &syn_array, &syn_array_count);
    auto stop = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start);
    std::cout << index << "] :  '" << matchmaker::at(index, nullptr) << "' ";
    if (!found)
        std::cout << "(index if existed) ";
    std::cout << " syn:  ";
    for (int j = 0; j < syn_array_count - 1; ++j)
        std::cout << matchmaker::at(syn_array[j], nullptr) << ", ";
    if (syn_array_count > 0)
        std::cout << matchmaker::at(syn_array[syn_array_count - 1], nullptr);
    else
        std::cout << " NONE AVAILABLE";
    if (shell.show_timing)
        std::cout << "\n       -------> lookup + synonym retrieval time: "
                  << duration.count() << " nanoseconds";
    std::cout << std::endl;
}


static void run_a(Shell & shell)
{
    bool found{false};
    if (shell.terms.size() < 2)
        return;

    std::cout << "       [";
    auto start = std::chrono::steady_clock::now();
    int const index = matchmaker::lookup(shell.line.substr(3).c_str(), &found);
    if (index == matchmaker::count())
    {
        std::cout << matchmaker::count() << "], (would be new last word)" << std::endl;
        return;
    }
    int const * ant_array{nullptr};
    int ant_array_count{0};
    matchmaker::antonyms(index, &ant_array, &ant_array_count);
    auto stop = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start);
    std::cout << index << "] :  '" << matchmaker::at(index, nullptr) << "' ";
    if (!found)
        std::cout << "(index if existed) ";
    std::cout << " ant:  ";
    for (int j = 0; j < ant_array_count - 1; ++j)
        std::cout << matchmaker::at(ant_array[j], nullptr) << ", ";
    if (ant_array_count > 0)
        std::cout << matchmaker::at(ant_array[ant_array_count - 1], nullptr);
    else
        std::cout << " NONE AVAILABLE";
    if (shell.show_timing)
        std::cout << "\n       -------> lookup + antonym retrieval time: "
                  << duration.count() << " nanoseconds";
    std::cout << std::endl;
}


static void run_itl(Shell & shell)
{
    if (shell.terms.size() < 3)
        return;

    int start{0}; try { start = std::stoi(shell.terms[1]); } catch (...) { return; }
    int count{0}; try { count = std::stoi(shell.terms[2]); } catch (...) { return; }

    long long const end{(long long) start + count};
    for (int i = std::max(start, 0); i < matchmaker::count() && i < end; ++i)
    {
        int word_len{0};
        char const * word = matchmaker::at(matchmaker::from_longest(i), &word_len);
        std::cout << "       [" << std::setw(shell.index_digits) << matchmaker::from_longest(i)
                    << "], length[" << std::setw(shell.index_digits) << i << "]  "
                    << word << " has " << word_len << " characters" << std::endl;
    }
}


static void run_len(Shell & shell)
{
    std::cout << "The following length indexes can be used with ':itl'" << std::endl;

    int index{0};
    int count{0};

    int const * lengths_array{nullptr};
    int lengths_array_count{0};
    matchmaker::lengths(&lengths_array, &lengths_array_count);

    for (int i = 0; i < lengths_array_count; ++i)
    {
        auto & l = lengths_array[i];

        if (matchmaker::length_location(l, &index, &count))
            std::cout << "    " << std::setw(shell.index_digits) << l
                        << " letter terms begin at index [" << std::setw(shell.index_digits)
                        << index << "] with a count of: " << std::to_string(count) << std::endl;
        else
            std::cout << "index [" << l << "] out of bounds! expected range: [0.."
                        << matchmaker::count() << "]" << std::endl;
    }
}


static void run_e(Shell & shell)
{
    if (shell.terms.size() < 2)
        return;

    int index{0}; try { index = std::stoi(shell.line.substr(3)); } catch (...) { return; }

    int const * embedded_terms;
    int count{0};
    matchmaker::embedded(index, &embedded_terms, &count);
    char const * compound_word = matchmaker::at(index, nullptr);

    std::cout << "       [" << std::setw(shell.index_digits) << index << "], length["
                << std::setw(shell.index_digits) << matchmaker::as_longest(index) << "] :  '"
                << compound_word << "'\n   *** has the following embedded terms: ***\n";
    for (int i = 0; i < count; ++i)
        std::cout << "       --> [" << std::setw(shell.index_digits) << embedded_terms[i] << "], length["
                    << std::setw(shell.index_digits) << matchmaker::as_longest(embedded_terms[i])
                    << "] :  '" << matchmaker::at(embedded_terms[i], nullptr) << "'\n";
    std::cout << std::flush;
}


static void run_books(Shell &)
{
    std::cout << "The number of books in the library is: " << matchmaker::book_count()
              << std::endl << std::endl;
    for (int i = 0; i < matchmaker::book_count(); ++i)
    {
        std::cout << "    [" << std::to_string(i) << "]\n"
                    << "           title: ";
        int const * title{nullptr};
        int title_count{0};
        matchmaker::book_title(i, &title, &title_count);
        for (int t = 0; t < title_count; ++t)
            std::cout << matchmaker::at(title[t], nullptr);

        std::cout << "\n          author: ";
        int const * author{nullptr};
        int author_count{0};
        matchmaker::book_author(i, &author, &author_count);
        for (int t = 0; t < author_count; ++t)
            std::cout << matchmaker::at(author[t], nullptr);

        std::cout << "\n        chapters: "
                    << std::to_string(matchmaker::chapter_count(i)) << "\n" << std::endl;
    }
}


static void run_book(Shell & shell)
{
    if (shell.terms.size() < 2)
        return;

    int book_index{0}; try { book_index = std::stoi(shell.line.substr(6)); } catch (...) { return; }

    std::cout << "Reading book [" << shell.terms[1] << "]...\n"
              << "\n               title: ";
    int const * title{nullptr};
    int title_count{0};
    matchmaker::book_title(book_index, &title, &title_count);
    for (int t = 0; t < title_count; ++t)
        std::cout << matchmaker::at(title[t], nullptr);

    std::cout << "\n              author: ";
    int const * author{nullptr};
    int author_count{0};
    matchmaker::book_author(book_index, &author, &author_count);
    for (int t = 0; t < author_count; ++t)
        std::cout << matchmaker::at(author[t], nullptr);

    std::cout << "\n            chapters: "
                << std::to_string(matchmaker::chapter_count(book_index)) << "\n" << std::endl;

    for (int ch = 0; ch < matchmaker::chapter_count(book_index); ++ch)
    {
        std::cout << "\n***********************************************************************\n";
        std::cout << "   chapter title: ";
        int const * ch_title{nullptr};
        int ch_title_count{0};
        matchmaker::chapter_title(book_index, ch, &ch_title, &ch_title_count);
        for (int t = 0; t < ch_title_count; ++t)
            std::cout << matchmaker::at(ch_title[t], nullptr);

        std::cout << "\nchapter subtitle: ";
        int const * ch_subtitle{nullptr};
        int ch_subtitle_count{0};
        matchmaker::chapter_subtitle(book_index, ch, &ch_subtitle, &ch_subtitle_count);
        for (int t = 0; t < ch_subtitle_count; ++t)
            std::cout << matchmaker::at(ch_subtitle[t], nullptr);
        std::cout << "\n-----------------------------------------------------------------------"
                  << std::endl;
        for (int p = 0; p < matchmaker::paragraph_count(book_index, ch); ++p)
        {
            for (int w = 0; w < matchmaker::word_count(book_index, ch, p); ++w)
            {
                int ancestor_count = 0;
                int const * ancestors;
                int index_within_first_ancestor{-1};
                int term = matchmaker::word(book_index,
                                            ch,
                                            p,
                                            w,
                                            &ancestors,
                                            &ancestor_count,
                                            &index_within_first_ancestor,
                                            nullptr);

                std::cout << " " << matchmaker::at(term, nullptr);
            }
            std::cout << std::endl;
        }
        std::cout << "***********************************************************************\n\n\n"
                  << std::endl;
    }
}


static void run_p(Shell & shell)
{
    if (shell.terms.size() != 5)
        return;

    int bk{0}; try { bk = std::stoi(shell.terms[1]); } catch (...) { return; }
    int ch{0}; try { ch = std::stoi(shell.terms[2]); } catch (...) { return; }
    int par{0}; try { par = std::stoi(shell.terms[3]); } catch (...) { return; }
    int wrd{0}; try { wrd = std::stoi(shell.terms[4]); } catch (...) { return; }

    int ancestor_count{0};
    int const * ancestors{nullptr};
    int index_within_first_ancestor{-1};
    int term = matchmaker::word(
                   bk,
                   ch,
                   par,
                   wrd,
                   &ancestors,
                   &ancestor_count,
                   &index_within_first_ancestor,
                   nullptr
               );

    std::cout << "\n"
              << "\n         given term: " << term
              << "\n        term as str: " << matchmaker::at(term, nullptr)
              << "\n          ancestors:";

    for (int i = 0; i < ancestor_count; ++i)
        std::cout << " " << ancestors[i];

    std::cout << "\n    ancestors (str): ";

    for (int i = 0; i < ancestor_count; ++i)
        std::cout << " " << matchmaker::at(ancestors[i], nullptr);

    std::cout << "\nindex within parent: " << index_within_first_ancestor << std::endl;
}


static void run_loc(Shell & shell)
{
    if (shell.terms.size() < 2)
        return;

    int search_word{0}; try { search_word = std::stoi(shell.line.substr(5)); } catch (...) { return; }

    int const * book_indexes{nullptr};
    int const * chapter_indexes{nullptr};
    int const * paragraph_indexes{nullptr};
    int const * word_indexes{nullptr};
    int count{0};
    matchmaker::locations(search_word,
                          &book_indexes,
                          &chapter_indexes,
                          &paragraph_indexes,
                          &word_indexes,
                          &count);
    std::cout << matchmaker::at(search_word, nullptr) << "\n";
    for (int i = 0; i < count; ++i)
    {
        std::cout << "  ----> ("
                  << std::to_string(book_indexes[i]) << ", "
                  << std::to_string(chapter_indexes[i]) << ", "
                  << std::to_string(paragraph_indexes[i]) << ", "
                  << std::to_string(word_indexes[i]) << ")" << std::endl;
    }
    if (count == 0)
        std::cout << "  ----> NONE!" << std::endl;
}


static void run_bases(Shell &)
{
    for (std::string const & line : bases::lines(bases::all()))
        std::cout << line << "\n";
    std::cout << std::flush;
}


// opens the base named by the rest of the line, and writes it as the base chosen last
static void run_base(Shell & shell)
{
    if (shell.terms.size() < 2)
        return;

    std::string const name = shell.line.substr(shell.terms[0].size() + 1);
    std::string problem = bases::open(name);
    set_index_digits(shell);
    if (problem.empty())
        problem = bases::choose(name);
    if (problem.empty())
        std::cout << "the base " << name << " is open" << std::endl;
    else
        std::cout << problem << std::endl;
}


static void run_about(Shell & shell)
{
    if (shell.terms.size() < 2)
        return;

    for (std::string const & line : bases::about_lines(shell.line.substr(shell.terms[0].size() + 1)))
        std::cout << line << "\n";
    std::cout << std::flush;
}


static void run_go(Shell & shell)
{
    Interface::Type const to = shell.terms.size() == 2 ? interface_named(shell.terms[1]) : Interface::nil;
    if (!to.is_nil() && to.as_reachable())
    {
        shell.leave = true;
        shell.next = to;
        return;
    }
    if (to.is_nil())
        print_go_names();
    else
        std::cout << shell.terms[1] << " is not in this run" << std::endl;
}


static void run_q(Shell & shell)
{
    shell.leave = true;
}


static void run_help(Shell & shell)
{
    shell.help = !shell.help;
}


static void run_lookup(Shell & shell)
{
    bool found{false};
    std::cout << "       [";
    auto start = std::chrono::steady_clock::now();
    int const index = matchmaker::lookup(shell.line.c_str(), &found);
    auto stop = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start);
    if (index < matchmaker::count())
    {
        std::cout << index << "], length[" << matchmaker::as_longest(index) << "] :  '"
                    << matchmaker::at(index, nullptr) << "' ";
        if (!found)
            std::cout << "(index if existed) ";
    }
    else
    {
        std::cout << matchmaker::count() << "], (would be new last word)";
    }
    if (shell.show_timing)
        std::cout << "       lookup time: " << duration.count() << " nanoseconds";
    std::cout << std::endl;
}


// a form a command is typed in, for the help: the values it takes and what it does
struct Usage
{
    std::string takes;
    std::string help;
};

using Run = void (*)(Shell &);

// the shell's commands in the order of its help. A line that names none of them is looked up as a word,
// so nil runs the lookup
PROPERTYx2_MATCHABLE(
    Usage, usage,
    Run, run,
    Command,
    _cln_it,
    _cln_pos,
    _cln_s,
    _cln_a,
    _cln_itl,
    _cln_len,
    _cln_e,
    _cln_books,
    _cln_book,
    _cln_loc,
    _cln_p,
    _cln_bases,
    _cln_base,
    _cln_about,
    _cln_go,
    _cln_q,
    _cln_help
)
MATCHABLE_NIL_PROPERTY_VALUE(Command, run, run_lookup)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_it, run, run_it)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_pos, run, run_pos)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_s, run, run_s)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_a, run, run_a)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_itl, run, run_itl)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_len, run, run_len)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_e, run, run_e)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_books, run, run_books)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_book, run, run_book)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_loc, run, run_loc)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_p, run, run_p)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_bases, run, run_bases)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_base, run, run_base)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_about, run, run_about)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_go, run, run_go)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_q, run, run_q)
MATCHABLE_VARIANT_PROPERTY_VALUE(Command, _cln_help, run, run_help)
MATCHABLE_VARIANT_PROPERTY_VALUES(
    Command, _cln_it, usage, {"<index> <count>", "to iterate <count> terms from <index>"}
)
MATCHABLE_VARIANT_PROPERTY_VALUES(Command, _cln_pos, usage, {"<word>", "for parts of speech of <word>"})
MATCHABLE_VARIANT_PROPERTY_VALUES(Command, _cln_s, usage, {"<word>", "for synonyms of <word>"})
MATCHABLE_VARIANT_PROPERTY_VALUES(Command, _cln_a, usage, {"<word>", "for antonyms of <word>"})
MATCHABLE_VARIANT_PROPERTY_VALUES(
    Command, _cln_itl, usage, {"<index> <count>", "like ':it' but uses length indexes"}
)
MATCHABLE_VARIANT_PROPERTY_VALUES(Command, _cln_len, usage, {"", "to list length index offsets"})
MATCHABLE_VARIANT_PROPERTY_VALUES(Command, _cln_e, usage, {"<index>", "to list embedded terms"})
MATCHABLE_VARIANT_PROPERTY_VALUES(Command, _cln_books, usage, {"", "to list books"})
MATCHABLE_VARIANT_PROPERTY_VALUES(Command, _cln_book, usage, {"<index>", "to read a book"})
MATCHABLE_VARIANT_PROPERTY_VALUES(
    Command, _cln_loc, usage, {"<index>", "to locate all occurrences of a word"}
)
MATCHABLE_VARIANT_PROPERTY_VALUES(
    Command, _cln_p, usage, {"<b> <ch> <p> <w>", "show a word's parent and index within parent"}
)
MATCHABLE_VARIANT_PROPERTY_VALUES(Command, _cln_bases, usage, {"", "to list the bases of the root"})
MATCHABLE_VARIANT_PROPERTY_VALUES(
    Command, _cln_base, usage, {"<base>", "to open a base, at later starts too"}
)
MATCHABLE_VARIANT_PROPERTY_VALUES(
    Command, _cln_about, usage, {"<base>", "to show everything a base's about says"}
)
MATCHABLE_VARIANT_PROPERTY_VALUES(Command, _cln_q, usage, {"", "to quit"})
MATCHABLE_VARIANT_PROPERTY_VALUES(Command, _cln_help, usage, {"", "to toggle help"})


// :go is typed with the name of an interface, so it has a form for each one that can open in this run
static void set_go_usage()
{
    static matchable::MatchBox<Interface::Type, std::string> const help{
        {Interface::Words::grab(), "to go to the terminal windows"},
        {Interface::Books::grab(), "to go to the window"},
    };
    std::vector<Usage> usage;
    for (Interface::Type const & i : Interface::variants())
        if (i != Interface::Shell::grab() && i.as_reachable())
            usage.push_back({go_name(i), help.at(i)});
    Command::_cln_go::grab().set_usage_vect(usage);
}


static void print_prompt(bool help)
{
    std::cout << "\n\n";
    if (help)
    {
        std::cout << "{ just enter a word for lookup                                                }\n"
                  << "{ prefix the word with '!' for completion                                     }\n";
        for (Command::Type const & command : Command::variants())
            for (Usage const & usage : command.as_usage_vect())
                std::cout << "{ use  " << std::left << std::setw(27)
                          << command.as_string() + (usage.takes.empty() ? "" : " " + usage.takes)
                          << std::setw(44) << usage.help << std::right << "}\n";
        std::cout << "matchmaker (" << matchmaker::count() << ") $  ";
    }
    else
    {
        std::cout << "matchmaker (" << matchmaker::count() << ") { enter :help for help } $  ";
    }
}



Interface::Type completable_shell(std::vector<std::string> const & commands, bool show_timing)
{
    bool const batch{!commands.empty()};
    size_t next_command{0};
    Shell shell;
    shell.show_timing = show_timing;
    set_index_digits(shell);
    set_go_usage();

    while (!shell.leave)
    {
        std::string & line = shell.line;
        if (batch)
        {
            if (next_command == commands.size())
                return Interface::nil;
            line = commands[next_command++];
            std::cout << "\n\n$ " << line << std::endl;
        }
        else
        {
            print_prompt(shell.help);

            std::getline(std::cin, line);
            if (std::cin.fail() && std::cin.eof() && !isatty(STDIN_FILENO))
                return Interface::nil;
            if (std::cin.fail() || std::cin.eof() == 1)
            {
                std::cin.clear();
                std::cin.ignore();
                std::cout << "\ncommand failed! terminal resized?" << std::endl;
                std::getline(std::cin, line);
                continue;
            }
            if (!isatty(STDIN_FILENO))
                std::cout << "$ " << line << std::endl;
        }

        std::vector<std::string> & terms = shell.terms;
        terms.clear();
        std::stringstream ss(line);
        std::string token;
        while (std::getline(ss, token, ' '))
            terms.push_back(token);

        if (terms.size() == 0 || terms[0].length() == 0)
        {
            std::cout << std::endl;
            continue;
        }
        if (terms[0][0] == '!')
            run_complete(shell);
        else
            Command::from_string(terms[0]).as_run()(shell);
    }
    return shell.next;
}
