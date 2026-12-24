#pragma once

#include <filesystem>

// the program's root, the folder above the bin folder the program lies in, or nothing when it lies in none:
// the program ends at its start then, so that everything it does later has a root
std::filesystem::path program_root();
