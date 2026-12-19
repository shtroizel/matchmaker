#pragma once

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "array_cuts.h"
#include "array_files.h"
#include "ArrayData.h"



inline std::filesystem::path arrays_dir()
{
    return std::filesystem::path{ArrayData::nil.as_workspace_dir() + "/generated_src/arrays"};
}


// writes a shift, or another single int the library compiles in, as text in either form
inline bool write_value(std::string const & name, int value)
{
    return array_files::write_value(arrays_dir(), name, value);
}


// writes one of the arrays the library compiles in whole, in the reader's array form
inline bool write_array(std::string const & name, std::vector<int> const & values)
{
    return array_files::write_whole(arrays_dir(), ArrayData::nil.as_array_form(), name, values);
}


// writes one of the arrays the library compiles in units, in the reader's array form: each unit a source
// file of its own that defines the array of ints <name>_<unit>, and the list that names the units in order
inline bool write_units(std::string const & name, std::vector<std::vector<int>> const & units)
{
    return array_files::write_units(arrays_dir(), ArrayData::nil.as_array_form(), name, units);
}


// writes the ints kept per term, or per ordinal summation, in blocks of 1 << shift terms, the largest shift
// that keeps a block within the array budget, and the shift as shift_name. A block begins with where in it
// each of its terms' ints begin, and one entry more for where the last term's end. term_ints says how many
// ints each term has, and append(term, block) adds them to the block
template<typename Append>
bool write_term_blocks(
    std::string const & name,
    std::string const & shift_name,
    std::vector<int> const & term_ints,
    Append const & append
)
{
    std::vector<int> item_ints;
    item_ints.reserve(term_ints.size());
    for (int ints : term_ints)
        item_ints.push_back(1 + ints);
    int const shift = array_cuts::group_shift(item_ints, 1, ArrayData::nil.as_array_budget());

    int const term_count = (int) term_ints.size();
    std::vector<std::vector<int>> blocks;
    for (int first = 0; first < term_count; first += 1 << shift)
    {
        int const end = std::min(term_count, first + (1 << shift));
        std::vector<int> block;
        int start = end - first + 1;
        for (int term = first; term < end; ++term)
        {
            block.push_back(start);
            start += term_ints[term];
        }
        block.push_back(start);
        for (int term = first; term < end; ++term)
            append(term, block);
        blocks.push_back(std::move(block));
    }

    return write_value(shift_name, shift) && write_units(name, blocks);
}


// writes an array that is read an entry at a time, in units of 1 << shift entries
inline bool write_units(std::string const & name, std::vector<int> const & values, int shift)
{
    std::vector<std::vector<int>> units;
    for (size_t first = 0; first < values.size(); first += size_t{1} << shift)
        units.emplace_back(values.begin() + first,
                           values.begin() + std::min(values.size(), first + (size_t{1} << shift)));
    return write_units(name, units);
}
