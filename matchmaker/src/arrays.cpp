#include <span>

#include <tree.h>
#include <view.h>
#ifdef MM_ARRAYS_BINARY
#include <incbin.h>
#endif

#define MM_STR_(x) #x
#define MM_STR(x) MM_STR_(x)
#define MM_CAT_(a, b) a##b
#define MM_CAT(a, b) MM_CAT_(a, b)

#define MM_ARRAY leaf_firsts
#include "array.inc"
#define MM_ARRAY lengths
#include "array.inc"
#define MM_ARRAY length_firsts
#include "array.inc"
#define MM_ARRAY length_counts
#include "array.inc"
#define MM_ARRAY book_chapter_starts
#include "array.inc"
#define MM_ARRAY book_groups
#include "array.inc"
#define MM_ARRAY headings
#include "array.inc"
#define MM_ARRAY book_title_starts
#include "array.inc"
#define MM_ARRAY book_author_starts
#include "array.inc"

#define MM_UNITS from_longest
#include "units.inc"
#define MM_UNITS as_longest
#include "units.inc"
#define MM_UNITS used_in_book
#include "units.inc"
#define MM_UNITS locations
#include "units.inc"
#define MM_UNITS chapters
#include "units.inc"
#define MM_UNITS synonyms
#include "units.inc"
#define MM_UNITS antonyms
#include "units.inc"
#define MM_UNITS embedded
#include "units.inc"
#define MM_UNITS ordinal_summations
#include "units.inc"

namespace arrays
{
    constexpr int unit_shift{
#include "arrays/unit_shift.inc"
    };
    constexpr int location_shift{
#include "arrays/location_shift.inc"
    };
    constexpr int synonyms_shift{
#include "arrays/synonyms_shift.inc"
    };
    constexpr int antonyms_shift{
#include "arrays/antonyms_shift.inc"
    };
    constexpr int embedded_shift{
#include "arrays/embedded_shift.inc"
    };
    constexpr int ordinal_summations_shift{
#include "arrays/ordinal_summations_shift.inc"
    };
    constexpr int ordinal_summations_count{
#include "arrays/ordinal_summations_count.inc"
    };
}

constinit view::View view::current{
    .leaves = tree::leaves,
    .first_terms = tree::first_terms,
    .leaf_firsts = arrays::leaf_firsts,
    .lengths = arrays::lengths,
    .length_firsts = arrays::length_firsts,
    .length_counts = arrays::length_counts,
    .unit_shift = arrays::unit_shift,
    .from_longest = arrays::from_longest,
    .as_longest = arrays::as_longest,
    .used_in_book = arrays::used_in_book,
    .location_shift = arrays::location_shift,
    .locations = arrays::locations,
    .synonyms_shift = arrays::synonyms_shift,
    .antonyms_shift = arrays::antonyms_shift,
    .embedded_shift = arrays::embedded_shift,
    .synonyms = arrays::synonyms,
    .antonyms = arrays::antonyms,
    .embedded = arrays::embedded,
    .ordinal_summations_shift = arrays::ordinal_summations_shift,
    .ordinal_summations_count = arrays::ordinal_summations_count,
    .ordinal_summations = arrays::ordinal_summations,
    .book_chapter_starts = arrays::book_chapter_starts,
    .book_groups = arrays::book_groups,
    .chapters = arrays::chapters,
    .headings = arrays::headings,
    .book_title_starts = arrays::book_title_starts,
    .book_author_starts = arrays::book_author_starts,
};
