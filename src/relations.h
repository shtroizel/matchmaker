#pragma once



// each term's links to other terms as alphabetic indexes, read from the arrays the stage 1 reader writes
namespace relations
{
    enum Kind
    {
        synonyms,
        antonyms,
        embedded,
        definition,
        kind_count
    };

    // index must be the alphabetic index of a term
    void get(Kind kind, int index, int const * * terms, int * count);
}
