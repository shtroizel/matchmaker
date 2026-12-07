#pragma once



// The terms by alphabetic index, for the tasks that run once every word is known. Each function answers
// from the word table (Stage0Data.h) as libmatchmaker's function of its name answers from the library
int mm_count();
char const * mm_at(int index, int * length);
int mm_lookup(char const * term, bool * found);
void mm_lookup_any_case(char const * term, int * start, int * length);
int mm_ordinal_summation(int index);
