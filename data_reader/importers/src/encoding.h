#pragma once

#include <string>

#include <matchable/matchable.h>



// the encodings of the source files that aren't UTF-8. Each gives every byte from 128 a character, and
// leaves the bytes below 128 as they are
MATCHABLE(Encoding, mac_mns_roman, code_mns_page_mns_437)


namespace encoding
{
    // the bytes of a source file as UTF-8 text: read as the encoding, or as UTF-8 already when it is nil;
    // false with an error that names the line for bytes that aren't UTF-8
    bool to_utf8(
        Encoding::Type encoding,
        std::string const & bytes,
        std::string & text,
        std::string & error
    );
}
