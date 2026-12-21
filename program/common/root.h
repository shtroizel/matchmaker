#pragma once

#include <filesystem>

// the program's root, the folder above the bin folder the program lies in, or nothing when it lies in none
std::filesystem::path program_root();
