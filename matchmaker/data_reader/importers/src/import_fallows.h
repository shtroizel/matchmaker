#pragma once

#include <string>

#include <Import.h>



// each KEY: with the words of the SYN: and ANT: lists under it, a list running to its first period, and
// each word of a list as a word of its own; a key or a word with a byte that is no letter and no hyphen
// is dropped. All in lower case: the book is a scan that capitalizes words as typography, at the start
// of its lines and at random within them, so a word of it means its lower case form where a dictionary
// has that
bool import_fallows(
    Import::Type import,
    std::string const & input,
    dataset::Contributions & contributions,
    std::string & error
);

GROW_MATCHABLE(Import, fallows)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, fallows, run, &import_fallows)
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, fallows, file, "51155/51155-0.txt")
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, fallows, title, "A Complete Dictionary of Synonyms and Antonyms")
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, fallows, author, "Samuel Fallows")
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, fallows, source, "51155-0.txt of Project Gutenberg ebook 51155")
MATCHABLE_VARIANT_PROPERTY_VALUE(Import, fallows, license, "public domain; the author died in 1922")
