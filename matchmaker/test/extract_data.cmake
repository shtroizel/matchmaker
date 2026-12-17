# cmake -DDATA=<data_reader/data> -DOUT=<dir> -P extract_data.cmake
# Unpacks the sources into <dir> with the layout the data readers install, and copies each dataset written
# by hand, a file of <data_reader/data>, beside them. A folder whose archives are unpacked and not changed
# since is left as it is; any other is emptied first, so it holds what its archives hold now.

set(archives_3201 3201.zip files.zip)
set(archives_3202 3202.zip files.zip)
set(archives_3203 3203.zip files.zip)
set(archives_51155 51155-0.zip)
set(archives_Crumbs Crumbs.tar.gz)
foreach(source 3201 3202 3203 51155 Crumbs)
    set(stamp ${OUT}/${source}/.unpacked)
    set(changed FALSE)
    foreach(name ${archives_${source}})
        if (NOT EXISTS ${stamp} OR ${DATA}/${source}/${name} IS_NEWER_THAN ${stamp})
            set(changed TRUE)
        endif()
    endforeach()
    if (changed)
        file(REMOVE_RECURSE ${OUT}/${source})
        file(MAKE_DIRECTORY ${OUT}/${source})
        foreach(name ${archives_${source}})
            execute_process(
                COMMAND ${CMAKE_COMMAND} -E tar xf ${DATA}/${source}/${name}
                WORKING_DIRECTORY ${OUT}/${source}
                RESULT_VARIABLE result
            )
            if (NOT result EQUAL 0)
                message(FATAL_ERROR "failed to unpack ${DATA}/${source}/${name}")
            endif()
        endforeach()
        file(TOUCH ${stamp})
    endif()
endforeach()
file(GLOB written_by_hand LIST_DIRECTORIES false ${DATA}/*)
foreach(path ${written_by_hand})
    get_filename_component(name ${path} NAME)
    configure_file(${path} ${OUT}/${name} COPYONLY)
endforeach()
