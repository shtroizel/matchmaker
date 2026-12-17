#pragma once

#include <string>



namespace sha256
{
    // the SHA-256 of the bytes, as the 64 lower-case hexadecimal digits sha256sum prints
    std::string of(std::string const & bytes);

    // of() a file's bytes; empty for a file that can't be read
    std::string of_file(std::string const & path);
}
