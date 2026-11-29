#pragma once

// the binary form of the generated arrays: MM_INCBIN(name, path); defines the read-only array of ints
// mm_arrays_<name> from the file at path, which the assembler includes whole, and MM_INCBIN_SYMBOL(name)
// on a declaration refers to it. The stage 1 reader writes the files in this machine's byte order

#define MM_INCBIN_STR_(x) #x
#define MM_INCBIN_STR(x) MM_INCBIN_STR_(x)
#define MM_INCBIN_NAME(name) "mm_arrays_" MM_INCBIN_STR(name)
#define MM_INCBIN_SYMBOL(name) __asm__(MM_INCBIN_NAME(name))

#if defined(__ELF__)
#define MM_INCBIN(name, path)                                                                              \
    __asm__(".pushsection .rodata." MM_INCBIN_NAME(name) ", \"a\"\n"                                       \
            ".globl " MM_INCBIN_NAME(name) "\n"                                                            \
            ".type " MM_INCBIN_NAME(name) ", STT_OBJECT\n"                                                 \
            ".balign 4\n"                                                                                  \
            MM_INCBIN_NAME(name) ":\n"                                                                     \
            ".incbin \"" path "\"\n"                                                                       \
            ".size " MM_INCBIN_NAME(name) ", . - " MM_INCBIN_NAME(name) "\n"                               \
            ".popsection\n")
#else
#error "the binary form of the generated arrays needs an ELF target: build with --array_form=text"
#endif
