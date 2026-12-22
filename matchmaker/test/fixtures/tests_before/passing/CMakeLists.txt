cmake_minimum_required(VERSION 3.16.3)

# tests for tests_before_check.py: each leaves a file named after it in the build directory, and a bake
# leaves out the one labeled mini_build
project(tests_before NONE)
enable_testing()
foreach(name ran left_out)
    add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -E touch ${CMAKE_CURRENT_BINARY_DIR}/${name})
endforeach()
set_tests_properties(left_out PROPERTIES LABELS mini_build)
