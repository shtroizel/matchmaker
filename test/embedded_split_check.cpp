// embedded_split_check: the stage 1 reader's split of a term into the terms embedded in it, on small
// dictionaries, with the lookups it makes counted
#include <algorithm>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include <embedded_split.h>



namespace
{
    int failures{0};

    void expect(bool ok, std::string const & what)
    {
        if (!ok && ++failures <= 20)
            std::cout << "FAIL: " << what << std::endl;
    }


    std::string shown(std::vector<std::string> const & pieces)
    {
        std::string s{"["};
        for (size_t i = 0; i < pieces.size(); ++i)
            s += (i == 0 ? "\"" : ", \"") + pieces[i] + "\"";
        return s + "]";
    }


    // splits term with a dictionary of the given terms, and expects the pieces and at most max_lookups
    // lookups
    void check(std::string const & term, std::vector<std::string> terms,
               std::vector<std::string> const & expected, int max_lookups, std::string const & what)
    {
        std::sort(terms.begin(), terms.end());
        int lookups{0};
        auto const lookup = [&](std::string_view piece)
        {
            ++lookups;
            auto const found = std::lower_bound(terms.begin(), terms.end(), piece);
            return found != terms.end() && *found == piece ? (int) (found - terms.begin()) : -1;
        };

        std::vector<int> indexes{7, 7};
        bool const split = embedded_split::split(term, lookup, indexes);
        std::vector<std::string> pieces;
        for (int index : indexes)
            pieces.push_back(index >= 0 && index < (int) terms.size() ? terms[index] : "?");

        std::string const where = "\"" + term + "\": " + what + ": got " + shown(pieces) + " ";
        expect(split == !expected.empty(), where + (expected.empty() ? "has no split" : "splits"));
        expect(pieces == expected, where + "expected " + shown(expected));
        expect(lookups <= max_lookups,
               where + std::to_string(lookups) + " lookups, at most " + std::to_string(max_lookups));
    }
}



int main()
{
    check("jig-saw", {"-", "-s", "aw", "jig", "jig-saw", "saw"}, {"jig", "-", "saw"}, 10,
          "a piece that starts with a separator ends where the term is not inside a run of letters");
    check("half-starved", {"-", "-st", "half", "half-starved", "starved"}, {"half", "-", "starved"}, 20,
          "a suffix entry that cuts into a word leaves the separator to stand alone");
    check("self-sure", {"-", "-s", "self", "self-", "sure", "ure"}, {"self", "-", "sure"}, 10,
          "a piece that starts with a letter ends before a separator");
    check("ice cream cone", {" ", "cone", "cream", "ice", "ice cream", "ice cream cone"},
          {"ice cream", " ", "cone"}, 4, "the first piece is the longest, one lookup per allowed cut");
    check("big ice cream", {" ", "big", "cream", "ice", "ice cream", "big ice cream"},
          {"big", " ", "ice cream"}, 7, "the rest is one piece when it is a term");
    check("ice-cold", {"-", "ice", "ice-cold"}, {}, 10, "a term with a piece that is no term has no split");
    check("banana", {"a", "an", "ban", "banana", "na", "nana"}, {}, 0,
          "a term without a separator is never looked up");
    check("o'clock", {"'", "clock", "o", "o'", "o'clock"}, {}, 0, "an apostrophe is no separator");
    check("12", {"1", "12", "2"}, {"1", "2"}, 2, "digits are separators");
    check("4bark", {"4", "4bark", "bark"}, {"4", "bark"}, 2, "a digit before a word");
    check("[Q]", {"Q", "[", "[Q]", "]"}, {"[", "Q", "]"}, 5, "brackets around a word");
    check("  ", {" ", "  "}, {" ", " "}, 2, "two separators");
    check("a", {"a"}, {}, 0, "a term of one letter");
    check("", {}, {}, 0, "the empty term");

    std::cout << (failures == 0 ? "ok" : std::to_string(failures) + " failures") << std::endl;
    return failures == 0 ? 0 : 1;
}
