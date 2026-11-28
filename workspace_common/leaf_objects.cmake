# A build that compiles the leaves writes leaf_objects.cmake into its build directory: the workspace the
# leaves' sources and headers are in (leaves_workspace) and, for each leaf library, the leaves it holds
# (leaf_names_<lib>) and the objects made of them (leaf_objects_<lib>). A build given that file as
# LEAF_OBJECTS links each leaf library from those objects, so every leaf is compiled once.

# mm_leaf_objects_lines(<out> <lib> <leaves>...): the lines of leaf_objects.cmake for the leaf library
# matchmaker_<lib>, which this build compiles from these leaves
function(mm_leaf_objects_lines out lib)
    string(CONCAT lines
        "set(leaf_names_${lib} \"${ARGN}\")\n"
        "set(leaf_objects_${lib} \"$<TARGET_OBJECTS:matchmaker_${lib}>\")\n"
    )
    set(${out} "${lines}" PARENT_SCOPE)
endfunction()

# mm_leaf_objects(<out> <lib> <leaves>...): the objects LEAF_OBJECTS lists for matchmaker_<lib>. They are
# linked as the leaves the leaf table names for it, so the configure stops when the list is of other leaves
function(mm_leaf_objects out lib)
    if(NOT DEFINED leaf_names_${lib} OR NOT "${leaf_names_${lib}}" STREQUAL "${ARGN}")
        message(FATAL_ERROR "${LEAF_OBJECTS} doesn't list matchmaker_${lib} with the leaves tree.cmake "
                            "names here: configure and build the build that compiles the leaves, then "
                            "this one")
    endif()
    list(LENGTH leaf_objects_${lib} object_count)
    list(LENGTH ARGN leaf_count)
    if(NOT object_count EQUAL leaf_count)
        message(FATAL_ERROR "${LEAF_OBJECTS} lists ${object_count} objects for the ${leaf_count} leaves "
                            "of matchmaker_${lib}")
    endif()
    set(${out} "${leaf_objects_${lib}}" PARENT_SCOPE)
endfunction()
