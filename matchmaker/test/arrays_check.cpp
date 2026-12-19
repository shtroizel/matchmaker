// arrays_check
// Checks that the library gives each array the data reader writes the ints of its own file. The suite
// writes every file with one int that no other file has, and lists what each array must then hold: WHOLE
// for an array written whole, UNITS for one written in units (one unit here) and SHIFT for a single int,
// a shift or the count of ordinal summations.
#include <cstddef>
#include <iostream>

#include <tree.h>
#include <view.h>



tree::Leaf const tree::leaves[1]{};
char const * const tree::first_terms[1]{};



int main()
{
    int failures{0};
    auto const check =
        [&](char const * name, size_t size, int value, int expected)
        {
            if (size == 1 && value == expected)
                return;
            ++failures;
            std::cout << "FAIL: " << name << " holds " << size << " ints, the first " << value << ", not "
                      << expected << " alone" << std::endl;
        };

    view::View const & v = view::current;
#define WHOLE(name, value) check(#name, v.name.size(), v.name.empty() ? 0 : v.name[0], value);
#define UNITS(name, value) check(#name, v.name.size(), v.name.empty() ? 0 : v.name[0][0], value);
#define SHIFT(name, value) check(#name, 1, v.name, value);
#include "arrays_expected.inc"

    std::cout << (failures == 0 ? "arrays: ok" : "arrays: FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
