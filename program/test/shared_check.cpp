// shared_check [libmatchmaker.so]
// Checks the code completable and diggable share against a matchmaker library: the shim with no library
// and with one, the word filter's four rules, and the completion stack with the filter it owns. Built
// linked, it takes the linked library; built to load at run time, it loads the one named.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "CompletionStack.h"
#include "MatchmakerState.h"
#include "matchmaker.h"
#include "word_filter.h"



static int problems = 0;


static void check(bool ok, std::string const & what)
{
    if (!ok)
    {
        ++problems;
        std::cout << "problem: " << what << std::endl;
    }
}


static std::vector<int> passing(word_filter const & wf)
{
    std::vector<int> words;
    for (int i = 0; i < matchmaker::count(); ++i)
        if (wf.passes(i))
            words.push_back(i);
    return words;
}


static std::vector<int> longest_of(std::vector<int> const & words)
{
    std::vector<int> longest;
    for (int i : words)
        longest.push_back(matchmaker::as_longest(i));
    std::sort(longest.begin(), longest.end());
    return longest;
}


static std::vector<int> completed(std::string const & prefix)
{
    int start{0};
    int length{0};
    matchmaker::complete(prefix.c_str(), &start, &length);
    std::vector<int> words;
    for (int i = start; i < start + length; ++i)
        words.push_back(i);
    return words;
}


// the first letter whose completion meets the condition, or 0
template<typename Condition>
static char first_letter(Condition condition)
{
    for (int c = 1; c < 128; ++c)
        if (condition(completed(std::string(1, (char) c))))
            return (char) c;
    return 0;
}


static void check_without_library()
{
    int length{-1};
    std::string const word = matchmaker::at(0, &length);
    bool found{true};
    int start{0};
    int completion_length{-1};
    matchmaker::complete("a", &start, &completion_length);

    check(0 == matchmaker::count(), "count() without a library");
    check(word.empty() && 0 == length, "at() without a library");
    check(-1 == matchmaker::lookup("a", &found), "lookup() without a library");
    check(0 == completion_length, "complete() without a library");
}


static void check_filter_rules()
{
    for (auto logic : filter_logic::variants())
    {
        for (auto direction : filter_direction::variants())
        {
            word_filter wf;
            wf.logic = logic;
            wf.direction = direction;
            wf.attributes.set(word_attribute::name::grab());
            wf.attributes.set(word_attribute::place::grab());

            std::string const rule = logic.as_string() + " " + direction.as_string();
            for (int i = 0; i < matchmaker::count(); ++i)
            {
                bool const name = matchmaker::is_name(i);
                bool const place = matchmaker::is_place(i);
                bool const any = name || place;
                bool const both = name && place;
                bool expected{false};
                if (logic == filter_logic::or_logic::grab())
                    expected = direction == filter_direction::inclusive::grab() ? any : !any;
                else
                    expected = direction == filter_direction::inclusive::grab() ? both : !both;

                if (wf.passes(i) != expected)
                {
                    check(false, rule + " on word " + std::to_string(i));
                    break;
                }
            }
        }
    }

    word_filter none;
    check(passing(none).size() == (size_t) matchmaker::count(), "a filter with no attribute passes all");
}


static void check_completion_stack()
{
    CompletionStack cs;
    check(1 == cs.count(), "a new stack has one completion");
    check(cs.top().prefix.empty(), "a new stack's prefix is empty");
    check(cs.top().standard_completion == passing(cs.filter()), "the first completion is every word");
    check(cs.top().length_completion == longest_of(cs.top().standard_completion),
          "the first length completion is every word's length index, sorted");

    char const unsorted = first_letter(
        [](std::vector<int> const & words)
        {
            std::vector<int> longest;
            for (int i : words)
                longest.push_back(matchmaker::as_longest(i));
            return !std::is_sorted(longest.begin(), longest.end());
        }
    );
    check(0 != unsorted, "the library has a letter whose words are not in the order of their lengths");
    std::string const first = 0 == unsorted ? matchmaker::at(0, nullptr) : std::string(1, unsorted);
    cs.push(first[0]);
    check(2 == cs.count() && cs.top().prefix == first.substr(0, 1), "a push adds a completion");
    check(cs.top().standard_completion == completed(first.substr(0, 1)), "a push completes the prefix");
    check(cs.top().length_completion == longest_of(completed(first.substr(0, 1))),
          "a push sorts the length completion");

    cs.push('\x01');
    check(2 == cs.count(), "a push that makes no word is undone");

    cs.pop();
    cs.pop();
    check(1 == cs.count(), "the first completion is never popped");

    cs.filter().direction = filter_direction::inclusive::grab();
    cs.filter().attributes.set(word_attribute::used_spc_in_spc_Crumbs::grab());
    cs.push(first[0]);
    cs.clear_all();
    std::vector<int> used;
    for (int i = 0; i < matchmaker::count(); ++i)
        if (matchmaker::is_used_in_book(0, i))
            used.push_back(i);
    check(1 == cs.count(), "clear_all() keeps one completion");
    check(!used.empty(), "the library has words used in its first book");
    check(cs.top().standard_completion == used, "the stack's own filter chooses its first completion");

    auto used_of = [](std::vector<int> const & words)
    {
        std::vector<int> kept;
        for (int i : words)
            if (matchmaker::is_used_in_book(0, i))
                kept.push_back(i);
        return kept;
    };
    char const mixed = first_letter(
        [&](std::vector<int> const & words)
        {
            auto const kept = used_of(words);
            return !kept.empty() && kept.size() < words.size();
        }
    );
    check(0 != mixed, "the library has a letter with words used in its first book and words not");
    if (0 != mixed)
    {
        cs.push(mixed);
        check(cs.top().standard_completion == used_of(completed(std::string(1, mixed))),
              "the stack's own filter chooses what a push completes");
    }

    CompletionStack const & read_only = cs;
    check(read_only.filter().direction == filter_direction::inclusive::grab(),
          "the filter is read through a const stack");
}


int main(int argc, char ** argv)
{
    check_without_library();

#ifdef MM_DYNAMIC_LOADING
    if (argc != 2)
    {
        std::cerr << "usage: shared_check <libmatchmaker.so>" << std::endl;
        return 2;
    }
    char const * error = matchmaker::set_library(argv[1]);
    check(nullptr == error, std::string{"the library loads: "} + (nullptr == error ? "" : error));
    check(MatchmakerState::Instance::grab().as_state() == LibraryState::Loaded::grab(), "state Loaded");
#else
    (void) argc;
    (void) argv;
    matchmaker::set_library(nullptr);
    check(MatchmakerState::Instance::grab().as_state() == LibraryState::Linked::grab(), "state Linked");
#endif

    check(matchmaker::count() > 0, "the library has words");
    if (matchmaker::count() > 0)
    {
        check_filter_rules();
        check_completion_stack();
    }

    matchmaker::unset_library();
    check(0 == matchmaker::count(), "count() after unset_library()");

    std::cout << problems << " problems" << std::endl;
    return 0 == problems ? 0 : 1;
}
