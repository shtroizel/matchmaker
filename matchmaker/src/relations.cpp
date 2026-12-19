#include <relations.h>

#include <span>

#include <arrays.h>



void relations::get(Kind kind, int index, int const * * terms, int * count)
{
    static std::span<int const * const> const * const blocks[kind_count] = {
        &arrays::synonyms, &arrays::antonyms, &arrays::embedded
    };
    static int const * const shifts[kind_count] = {
        &arrays::synonyms_shift, &arrays::antonyms_shift, &arrays::embedded_shift
    };

    arrays::block_list(*blocks[kind], *shifts[kind], index, terms, count);
}
