#include <tree.h>

#include <algorithm>
#include <cstring>

#include <matchmaker/word_order.h>



namespace tree
{
    int count()
    {
        return view::current.leaf_firsts.back();
    }


    Leaf const & leaf_at(int index, int * index_in_leaf)
    {
        std::span<int const> const firsts = view::current.leaf_firsts;
        int const i = (int) (std::upper_bound(firsts.begin(), firsts.end() - 1, index) - firsts.begin())
                      - 1;
        *index_in_leaf = index - firsts[i];
        return view::current.leaves[i];
    }


    int first_index(int leaf)
    {
        return view::current.leaf_firsts[leaf];
    }


    int leaf_of(char const * term, size_t length)
    {
        char const * const * const firsts = view::current.first_terms;
        int first = 0;
        int remaining = leaf_count();
        while (remaining > 0)
        {
            int const step = remaining / 2;
            int const middle = first + step;
            if (mm_word_compare(term, length, firsts[middle], std::strlen(firsts[middle])) < 0)
            {
                remaining = step;
            }
            else
            {
                first = middle + 1;
                remaining -= step + 1;
            }
        }
        return first == 0 ? 0 : first - 1;
    }


    int lookup(char const * term, size_t length, bool * found)
    {
        if (nullptr != found)
            *found = false;

        if (length == 0)
            return 0;

        int const leaf = leaf_of(term, length);
        ::matchable::VariantNames const & names = view::current.leaves[leaf].names();
        int const position = names.lower_bound_by(
            [&](char const * name, size_t name_length)
                { return mm_word_compare(name, name_length, term, length) < 0; });
        if (nullptr != found)
            *found = position != names.size() && names.equals(position, term, length);
        return position + first_index(leaf);
    }
}
