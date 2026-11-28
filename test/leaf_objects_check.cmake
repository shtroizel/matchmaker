# cmake -DMATCHMAKER_ROOT=<root> -DCASE=<case> -P leaf_objects_check.cmake: a build that links its leaf
# libraries from another build's objects takes them from that build's list when the list is of the same
# leaves, and stops the configure when it is of other leaves, of fewer objects or has no such library
include(${MATCHMAKER_ROOT}/workspace_common/leaf_objects.cmake)

set(LEAF_OBJECTS /leaves/build/leaf_objects.cmake)
set(leaf_names_0 "la;lc")
set(leaf_objects_0 "/leaves/build/la.cpp.o;/leaves/build/lc.cpp.o")
set(leaf_names_1 "lb")
set(leaf_objects_1 "")

if(CASE STREQUAL "same_leaves")
    mm_leaf_objects(objects 0 la lc)
    if(NOT "${objects}" STREQUAL "/leaves/build/la.cpp.o;/leaves/build/lc.cpp.o")
        message(FATAL_ERROR "the objects of la and lc are ${objects}")
    endif()
    mm_leaf_objects_lines(lines 1 la lc)
    if(NOT "${lines}" STREQUAL
            "set(leaf_names_1 \"la;lc\")\nset(leaf_objects_1 \"$<TARGET_OBJECTS:matchmaker_1>\")\n")
        message(FATAL_ERROR "the lines for la and lc in matchmaker_1 are ${lines}")
    endif()
    message("leaf objects: ok")
elseif(CASE STREQUAL "other_leaves")
    mm_leaf_objects(objects 0 la lb)
elseif(CASE STREQUAL "other_order")
    mm_leaf_objects(objects 0 lc la)
elseif(CASE STREQUAL "fewer_objects")
    mm_leaf_objects(objects 1 lb)
elseif(CASE STREQUAL "no_library")
    mm_leaf_objects(objects 2 ld)
else()
    message(FATAL_ERROR "unknown CASE '${CASE}'")
endif()
