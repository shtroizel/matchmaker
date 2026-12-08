#!/usr/bin/env python3
# reader_defaults_check.py <data reader> <data dir> <datasets dir> <work dir>
# Checks the data reader's defaults: given its three directories alone, it writes what it writes with
# every dictionary, every book, a leaf budget of 170, an array budget of 1000000 and the binary form. Both
# runs go through reader_writes.py into the same work directory, since a unit of the binary form names
# its file by its full path. The thread count changes no file, so its default isn't checked.

import os
import subprocess
import sys

listing = [sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'reader_writes.py')]


def written(arguments):
    run = subprocess.run(listing + sys.argv[1:5] + arguments, stdout=subprocess.PIPE)
    if run.returncode != 0:
        sys.exit('reader_writes.py exited with ' + str(run.returncode))
    return run.stdout.decode().splitlines()


defaults = written([])
stated = written(['2', 'all', 'all', '170', '1000000', 'binary'])
differing = sorted(set(defaults) ^ set(stated))
for line in differing:
    print(('with the defaults only: ' if line in defaults else 'with the arguments only: ') + line)
print('%d files with the defaults, %d with the arguments' % (len(defaults), len(stated)))
sys.exit(1 if differing or not defaults else 0)
