# configures only: checks ARRAY_FORM and, given RECORD, the form a stage 1 reader recorded there
cmake_minimum_required(VERSION 3.16.3)
project(array_form_check CXX)
include(${MATCHMAKER_ROOT}/workspace_common/array_form.cmake)
mm_check_array_form("${ARRAY_FORM}")
if(DEFINED RECORD)
    mm_check_written_array_form("${ARRAY_FORM}" "${RECORD}")
endif()
message(STATUS "array form: ok")
