#pragma once

#include <span>



namespace tree
{
    struct Leaf;
}



// what the calls read: the leaves, and what the data reader writes as arrays of int. The reader cuts the
// large arrays, so that no compiled file holds more ints than its budget
namespace view
{
    struct View
    {
        // the leaves in word order (word_order.h), each leaf's first term, and each leaf's first index with
        // one entry more, the term count
        tree::Leaf const * leaves;
        char const * const * first_terms;
        std::span<int const> leaf_firsts;

        // the lengths terms have, ascending, with the length index of the first term of each length and
        // how many terms share it
        std::span<int const> lengths;
        std::span<int const> length_firsts;
        std::span<int const> length_counts;

        // arrays read an entry at a time are compiled in units of 1 << unit_shift entries: the term at
        // each length index as an alphabetic index, the length index of the term at each alphabetic index,
        // and for each book one bit per term, in ints of 32, set when the book uses the term (a book's ints
        // follow the book before it, and the term at alphabetic index i is bit i % 32 of the book's int
        // i / 32)
        int unit_shift;
        std::span<int const * const> from_longest;
        std::span<int const * const> as_longest;
        std::span<int const * const> used_in_book;

        // each term's locations in the books, compiled in blocks of 1 << location_shift terms. A block
        // begins with where in it each of its terms' locations begin, and one entry more for where the last
        // term's end; a term's locations are its books, then its chapters, its paragraphs and its words
        int location_shift;
        std::span<int const * const> locations;

        // each term's synonyms, antonyms and embedded terms as alphabetic indexes, each kind compiled in
        // blocks of 1 << its shift terms. A block begins with where in it each of its terms' list begins,
        // and one entry more for where the last term's ends
        int synonyms_shift;
        int antonyms_shift;
        int embedded_shift;
        std::span<int const * const> synonyms;
        std::span<int const * const> antonyms;
        std::span<int const * const> embedded;

        // the terms of each ordinal summation below ordinal_summations_count as alphabetic indexes,
        // ascending, compiled in blocks of 1 << ordinal_summations_shift summations as the links are
        int ordinal_summations_shift;
        int ordinal_summations_count;
        std::span<int const * const> ordinal_summations;

        // chapters are numbered through all books: a book's run from book_chapter_starts[b] up to
        // book_chapter_starts[b + 1]
        std::span<int const> book_chapter_starts;

        // a book's chapters are compiled in groups of 1 << shift chapters, the shift its own: book b's
        // first group is chapters[book_groups[2 * b]] and its shift is book_groups[2 * b + 1]. A group's
        // parts are arrays::chapter_part
        std::span<int const> book_groups;
        std::span<int const * const> chapters;

        // the terms of every book's title and author, with where each book's begin
        std::span<int const> headings;
        std::span<int const> book_title_starts;
        std::span<int const> book_author_starts;
    };

    // the view the calls read: the base's, compiled in
    extern View current;
}
