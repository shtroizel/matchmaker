#pragma once



#ifdef MATCHABLE_OMIT_BY_INDEX
matchable with by_index required for stage 1 reader
#endif
#include <matchable/matchable.h>

#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <vector>

#include <matchmaker/data_reader_common.h>

#include "array_files.h"


struct BookWord
{
    int word{-1};
    std::deque<int> ancestors;
    int first_ancestor_start_index{-1};
    int index_within_first_ancestor{-1};
    bool referenced{false};
};

struct Chapter
{
    std::vector<int> title;
    std::vector<int> subtitle;
    std::vector<std::vector<BookWord>> paragraphs;
};

struct Book
{
    std::vector<int> title;
    std::vector<int> author;
    std::vector<Chapter> chapters;
};

using IndexTable = std::vector<std::vector<int>>;

// synonyms, antonyms: each term's links as alphabetic indexes, by the term's own, in the order the library
// gives them
// walled: whether the term at an alphabetic index is a word of the walled dataset (read_links.h)
PROPERTYx13_MATCHABLE(
    std::string, workspace_dir,
    std::string, data_dir,
    std::string, datasets_dir,
    IndexTable, synonyms,
    IndexTable, antonyms,
    std::vector<bool>, walled,
    IndexTable, embedded_words,
    std::vector<int>, by_longest,
    std::vector<Book>, books,
    std::vector<uint32_t>, used_in_book,
    int, thread_count,
    int, array_budget,
    array_files::Form, array_form,

    Stage1Data
)
