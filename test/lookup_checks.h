#pragma once

#include <algorithm>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include <matchmaker/word_order.h>



// The checks of a dictionary's lookups. mini_library_check runs them on a library and
// reader0_lookups_check on the stage 0 reader's word table, so the table answers as the library does.
namespace lookup_checks
{
    // a dictionary's lookups; an index is a term's place in term order (word_order.h)
    struct Dictionary
    {
        std::function<int ()> count;
        // the term at an index within [0, count())
        std::function<std::string (int)> at;
        // the index of a term, or the index it would have, with found false
        std::function<int (std::string const &, bool &)> lookup;
        // a term's case forms: the index of the first, or the one such a form would have, and how many
        std::function<void (std::string const &, int &, int &)> lookup_any_case;
    };

    using Report = std::function<void (std::string const &)>;


    inline std::vector<std::string> all_terms(Dictionary const & dictionary)
    {
        std::vector<std::string> terms;
        for (int i = 0; i < dictionary.count(); ++i)
            terms.push_back(dictionary.at(i));
        return terms;
    }


    // each term, its upper case form, its key, the term with letters after it and the term without its
    // first byte, with a few words that are no term anywhere
    inline std::set<std::string> probes(std::vector<std::string> const & terms)
    {
        std::set<std::string> ret{"", "zzzz", "ZZZZ", " "};
        for (auto const & term : terms)
        {
            std::string upper = term;
            for (char & c : upper)
                if (c >= 'a' && c <= 'z')
                    c = (char) (c - 'a' + 'A');
            ret.insert({term, upper, mm_word_key(term), term + "zz", term.substr(1)});
        }
        return ret;
    }


    // every term looks itself up, and the terms are in strict order
    inline void terms(Dictionary const & dictionary, Report const & problem)
    {
        std::vector<std::string> const all = all_terms(dictionary);
        for (int i = 0; i < (int) all.size(); ++i)
        {
            bool found = false;
            if (dictionary.lookup(all[i], found) != i || !found)
                problem("lookup of the term at " + std::to_string(i) + " does not find " + all[i]);
            if (i > 0 && !mm_word_less(all[i - 1], all[i]))
                problem("terms out of order: " + all[i - 1] + ", " + all[i]);
        }
    }


    // a lookup gives the first index whose term is not before the word, and finds the word only when it
    // is the term there
    inline void lookup(Dictionary const & dictionary, Report const & problem)
    {
        std::vector<std::string> const all = all_terms(dictionary);
        for (auto const & probe : probes(all))
        {
            bool found = true;
            int const index = dictionary.lookup(probe, found);
            int const expected = (int) (std::lower_bound(all.begin(), all.end(), probe, mm_word_less) -
                                        all.begin());
            bool const expected_found = expected < (int) all.size() && all[expected] == probe;
            if (index != expected || found != expected_found)
                problem("lookup(\"" + probe + "\") gives " + std::to_string(index) +
                        (found ? ", found" : ", not found") + ", expected " + std::to_string(expected) +
                        (expected_found ? ", found" : ", not found"));
        }
    }


    // lookup in any case: the terms whose key equals the term's key, which sit together; with none, start
    // is where such a term would go
    inline void lookup_any_case(Dictionary const & dictionary, Report const & problem)
    {
        std::vector<std::string> const all = all_terms(dictionary);
        std::vector<std::string> keys;
        for (auto const & term : all)
            keys.push_back(mm_word_key(term));
        for (auto const & probe : probes(all))
        {
            int start = -1;
            int length = -1;
            dictionary.lookup_any_case(probe, start, length);
            std::string const key = mm_word_key(probe);
            auto const range = std::equal_range(keys.begin(), keys.end(), key);
            int const expected_start = (int) (range.first - keys.begin());
            int const expected_end = (int) (range.second - keys.begin());
            if (start != expected_start || length != expected_end - expected_start)
                problem("lookup_any_case(\"" + probe + "\") gives " + std::to_string(start) + " +" +
                        std::to_string(length) + ", expected " + std::to_string(expected_start) + " +" +
                        std::to_string(expected_end - expected_start));
        }
    }
}
