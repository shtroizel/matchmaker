# left_over.cmake: writes into DATA, a root's data, what is no data there, two names that begin with a
# dot: at its top the kind of file a fill leaves when it is stopped, and in a source's folder one that
# ends as an archive does. A bake is to read neither (mini_root_data_check.py)
file(WRITE ${DATA}/.shtroizel.1.filling "left by a fill that was stopped\n")
file(WRITE ${DATA}/Crumbs/.left.zip "no archive\n")
