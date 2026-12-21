cmake_minimum_required(VERSION 3.16.3)

# tests for tests_before_check.py: the ones of ../passing and one that fails
project(tests_before NONE)
enable_testing()
foreach(name ran left_out)
    add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -E touch ${CMAKE_CURRENT_BINARY_DIR}/${name})
endforeach()
set_tests_properties(left_out PROPERTIES LABELS mini_build)
add_test(NAME fails COMMAND ${CMAKE_COMMAND} -E false)
