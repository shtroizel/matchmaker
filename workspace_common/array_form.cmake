# The form the generated arrays are compiled in (ARRAY_FORM): binary, the stage 1 reader's binary files
# included whole by the assembler (.incbin), or text, C++ arrays of ints

# stops the configure for another form, or for the binary form where the compiler can't assemble it
function(mm_check_array_form form)
    if("${form}" STREQUAL "text")
        return()
    endif()
    if(NOT "${form}" STREQUAL "binary")
        message(FATAL_ERROR "ARRAY_FORM must be binary or text, not ${form}")
    endif()
    include(CheckCXXSourceCompiles)
    set(bin ${CMAKE_BINARY_DIR}/array_form_check.bin)
    file(WRITE ${bin} "abcd")
    set(CMAKE_REQUIRED_INCLUDES ${MATCHMAKER_ROOT}/src)
    check_cxx_source_compiles("
        #include <incbin.h>
        MM_INCBIN(check, \"${bin}\");
        extern int const check_ints[] MM_INCBIN_SYMBOL(check);
        int main() { return check_ints[0]; }
        " mm_assembles_incbin)
    if(NOT mm_assembles_incbin)
        message(FATAL_ERROR "${CMAKE_CXX_COMPILER} can't compile the generated arrays in binary form "
                            "(.incbin): build with --array_form=text (ARRAY_FORM)")
    endif()
endfunction()

# stops the configure when the stage 1 reader recorded another form in the file record; a workspace
# without the record holds text
function(mm_check_written_array_form form record)
    set(written text)
    if(EXISTS ${record})
        file(STRINGS ${record} written LIMIT_COUNT 1)
    endif()
    if(NOT "${written}" STREQUAL "${form}")
        message(FATAL_ERROR "the stage 1 reader wrote the generated arrays in ${written} form, "
                            "not ${form}: run it again with -r -f")
    endif()
endfunction()
