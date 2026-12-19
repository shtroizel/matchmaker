// defines the array named by MM_ARRAY, which the data reader writes whole, from its file of that name

#ifdef MM_ARRAYS_BINARY
// the file holds the array's count, and its ints are defined from the binary file of that name
extern int const MM_CAT(MM_ARRAY, _values)[] MM_INCBIN_SYMBOL(MM_ARRAY);
namespace arrays
{
    constexpr std::span<int const> MM_ARRAY{
        MM_CAT(MM_ARRAY, _values),
#include MM_STR(arrays/MM_ARRAY.inc)
    };
}
#else
// the 0 comes first so that an empty file still leaves an array
static int const MM_CAT(MM_ARRAY, _values)[] = {
    0,
#include MM_STR(arrays/MM_ARRAY.inc)
};
namespace arrays
{
    constexpr std::span<int const> MM_ARRAY{
        MM_CAT(MM_ARRAY, _values) + 1,
        sizeof(MM_CAT(MM_ARRAY, _values)) / sizeof(int) - 1
    };
}
#endif

#undef MM_ARRAY
