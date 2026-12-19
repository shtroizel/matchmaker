// defines the array named by MM_UNITS, which the data reader writes in units: a source file each, and
// the list of them this includes

namespace arrays
{
#ifdef MM_ARRAYS_BINARY
#define MM_UNIT(unit) extern int const unit[] MM_INCBIN_SYMBOL(unit);
#else
#define MM_UNIT(unit) extern int const unit[];
#endif
#include MM_STR(arrays/MM_UNITS.inc)
#undef MM_UNIT
}
// the nullptr comes first so that an empty list still leaves an array
static int const * const MM_CAT(MM_UNITS, _units)[] = {
    nullptr,
#define MM_UNIT(unit) arrays::unit,
#include MM_STR(arrays/MM_UNITS.inc)
#undef MM_UNIT
};
namespace arrays
{
    constexpr std::span<int const * const> MM_UNITS{
        MM_CAT(MM_UNITS, _units) + 1,
        sizeof(MM_CAT(MM_UNITS, _units)) / sizeof(int const *) - 1
    };
}

#undef MM_UNITS
