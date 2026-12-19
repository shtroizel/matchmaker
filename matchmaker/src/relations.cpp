#include <relations.h>

#include <span>

#include <arrays.h>
#include <view.h>



void relations::get(Kind kind, int index, int const * * terms, int * count)
{
    static std::span<int const * const> view::View::* const blocks[kind_count] = {
        &view::View::synonyms, &view::View::antonyms, &view::View::embedded
    };
    static int view::View::* const shifts[kind_count] = {
        &view::View::synonyms_shift, &view::View::antonyms_shift, &view::View::embedded_shift
    };

    arrays::block_list(view::current.*blocks[kind], view::current.*shifts[kind], index, terms, count);
}
