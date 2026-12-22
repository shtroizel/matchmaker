#!/usr/bin/env python3
# root_lists.py <folder of lists>... -- <root>...
# Gives each root the lists of the folders as its own: every file of a folder is written to
# <root>/data/lists under its name, over one that is there. A fill brings a list only where the root has
# none of its name, so a root keeps these whatever its data is filled from.

import os
import shutil
import sys

parted = sys.argv.index('--')
folders, roots = sys.argv[1:parted], sys.argv[parted + 1:]
for root in roots:
    lists = os.path.join(root, 'data', 'lists')
    os.makedirs(lists, exist_ok=True)
    names = []
    for folder in folders:
        for name in sorted(os.listdir(folder)):
            if os.path.isfile(os.path.join(folder, name)):
                shutil.copyfile(os.path.join(folder, name), os.path.join(lists, name))
                names.append(name)
    print('%s: %s' % (lists, ' '.join(names)))
