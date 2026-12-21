#pragma once

#include <cstddef>

#include "engine_source.h"

// DRIVER_CARRY(n, path) takes the file at path into the program whole, through the assembler, as the bytes
// from mm_carried_<n> up to mm_carried_<n>_end, and DRIVER_CARRIED(n) is that pair, a CarriedFile's begin
// and end. The system's GCC 11 has no #embed, and the assembler's .incbin is what the library's arrays
// are carried by (matchmaker/src/incbin.h)

#if defined(__ELF__)
#define DRIVER_CARRY(n, path)                                                                              \
    __asm__(".pushsection .rodata.mm_carried_" #n ", \"a\"\n"                                              \
            ".globl mm_carried_" #n "\n"                                                                   \
            ".globl mm_carried_" #n "_end\n"                                                               \
            "mm_carried_" #n ":\n"                                                                         \
            ".incbin \"" path "\"\n"                                                                       \
            "mm_carried_" #n "_end:\n"                                                                     \
            ".popsection\n");                                                                              \
    extern char const mm_carried_##n[] __asm__("mm_carried_" #n);                                          \
    extern char const mm_carried_##n##_end[] __asm__("mm_carried_" #n "_end");
#else
#error "the driver carries the engine's source through the assembler's .incbin, which needs an ELF target"
#endif
#define DRIVER_CARRIED(n) mm_carried_##n, mm_carried_##n##_end

namespace driver
{
    // written by engine_source.cmake into the build
    extern CarriedFile const carried[];
    extern std::size_t const carried_count;
}
