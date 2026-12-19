#pragma once

#include <span>



// how the arrays the calls read are laid out
namespace arrays
{
    // the list of an item of an array compiled in blocks of 1 << shift items, as the links are
    inline void block_list(std::span<int const * const> blocks, int shift, int item, int const * * ints,
                           int * count)
    {
        int const * const block = blocks[item >> shift];
        int const * const starts = block + (item & ((1 << shift) - 1));
        *ints = block + starts[0];
        *count = starts[1] - starts[0];
    }

    // a group of chapters begins with where in it each of these parts begins. Paragraphs, words,
    // ancestors and headings are numbered from the group's first, each level saying where the next
    // level's begin, with one entry more for where the last one's end: a chapter's paragraphs
    // (paragraph_starts), a paragraph's words (word_starts) and a word's ancestors (ancestor_starts, the
    // phrases around the word from the closest out). Each word has its term as an alphabetic index, its
    // place within its closest ancestor, and 1 when it is outside the main body of text. heading_starts
    // has two entries per chapter: where its title begins among the headings, then its subtitle
    namespace chapter_part
    {
        enum
        {
            paragraph_starts,
            word_starts,
            words,
            ancestor_starts,
            ancestors,
            within_first_ancestor,
            referenced,
            heading_starts,
            headings
        };
    }
}
