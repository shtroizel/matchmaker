#!/usr/bin/env python3
# toolchain_link.py <LLVM install> <name> <root>...
# Gives each root the pinned toolchain without building it there: makes <root>/toolchain/<name> a link to
# the LLVM install, <name> being the folder build_toolchain.py looks for. A link that is there is made
# anew, and what is no link is left as it is.

import os
import sys

install, name = sys.argv[1:3]
for root in sys.argv[3:]:
    link = os.path.join(root, 'toolchain', name)
    os.makedirs(os.path.dirname(link), exist_ok=True)
    if os.path.islink(link):
        os.remove(link)
    if not os.path.lexists(link):
        os.symlink(install, link)
    print(link + ' -> ' + os.path.realpath(link))
