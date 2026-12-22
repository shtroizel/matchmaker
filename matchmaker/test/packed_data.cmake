# cmake -DDATA=<fixture data> -DOUT=<dir> -P packed_data.cmake
# Packs the fixture data into <dir> the way matchmaker/data_reader/data is packed: what a source's folder
# holds lies there as one archive, a zip or, for Crumbs, a tar.gz, and each dataset written by hand is a
# file beside the folders.

file(REMOVE_RECURSE ${OUT})
file(GLOB entries RELATIVE ${DATA} ${DATA}/*)
foreach(entry ${entries})
    if (NOT IS_DIRECTORY ${DATA}/${entry})
        configure_file(${DATA}/${entry} ${OUT}/${entry} COPYONLY)
        continue()
    endif()
    file(MAKE_DIRECTORY ${OUT}/${entry})
    file(GLOB members RELATIVE ${DATA}/${entry} ${DATA}/${entry}/*)
    if (entry STREQUAL "Crumbs")
        set(pack czf ${OUT}/${entry}/${entry}.tar.gz)
    else()
        set(pack cf ${OUT}/${entry}/${entry}.zip --format=zip)
    endif()
    execute_process(
        COMMAND ${CMAKE_COMMAND} -E tar ${pack} ${members}
        WORKING_DIRECTORY ${DATA}/${entry}
        RESULT_VARIABLE result
    )
    if (NOT result EQUAL 0)
        message(FATAL_ERROR "failed to pack ${DATA}/${entry}")
    endif()
endforeach()
