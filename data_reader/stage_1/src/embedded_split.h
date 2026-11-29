#pragma once

#include <cstddef>
#include <string_view>
#include <vector>



// how the stage 1 reader splits a term into the terms embedded in it: pieces that are terms and that
// concatenate to the whole term, cut only where the term is not inside a run of letters
namespace embedded_split
{
    // letters and the apostrophe make up words; every other byte separates them
    inline bool is_separator(char ch)
    {
        return ch != '\'' && (ch < 'A' || (ch > 'Z' && ch < 'a') || ch > 'z');
    }


    // whether term[at, end) may be a piece: it ends before a separator, or, when it starts with one, after
    // one. Each piece starts where the one before it ends, so none starts or ends inside a run of letters
    inline bool is_piece(std::string_view term, size_t at, size_t end)
    {
        return is_separator(term[end]) || (is_separator(term[at]) && is_separator(term[end - 1]));
    }


    // splits term into pieces that are terms: from the start, each time the longest piece there may be,
    // and the rest whole once it is a term. lookup(piece) gives the index of the term spelled piece, or a
    // negative number when there is none. Returns whether term splits; pieces holds their indexes, or
    // nothing
    template<typename Lookup>
    bool split(std::string_view term, Lookup const & lookup, std::vector<int> & pieces)
    {
        pieces.clear();
        size_t at{0};
        while (at < term.size())
        {
            int index{-1};
            size_t end{term.size() - 1};
            for (; end > at; --end)
                if (is_piece(term, at, end) && (index = lookup(term.substr(at, end - at))) >= 0)
                    break;
            if (end == at)
            {
                pieces.clear();
                return false;
            }
            pieces.push_back(index);
            at = end;

            int const rest{lookup(term.substr(at))};
            if (rest >= 0)
            {
                pieces.push_back(rest);
                at = term.size();
            }
        }
        return !pieces.empty();
    }
}
