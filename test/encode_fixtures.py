#!/usr/bin/env python3
# encode_fixtures.py <sources dir> <output dir>
# Writes each file under <sources dir>/<encoding>/, kept as UTF-8 with LF line ends, to the same path under
# <output dir> in that encoding with CR LF line ends, as the Moby files have them. The encodings are named
# as the importers' Encoding variants.

import os
import shutil
import sys

CODECS = {'mac-roman': 'mac_roman', 'code-page-437': 'cp437'}

sources, output = sys.argv[1:3]
shutil.rmtree(output, ignore_errors=True)
written = 0
for encoding in sorted(os.listdir(sources)):
    if encoding not in CODECS:
        sys.exit(encoding + ' is none of: ' + ' '.join(sorted(CODECS)))
    root = os.path.join(sources, encoding)
    for directory, _, names in os.walk(root):
        for name in names:
            path = os.path.join(directory, name)
            with open(path, encoding='utf-8', newline='') as f:
                text = f.read()
            target = os.path.join(output, os.path.relpath(path, root))
            if os.path.exists(target):
                sys.exit(os.path.relpath(path, root) + ' is in two encodings')
            os.makedirs(os.path.dirname(target), exist_ok=True)
            with open(target, 'wb') as f:
                f.write(text.replace('\n', '\r\n').encode(CODECS[encoding]))
            written += 1
if written == 0:
    sys.exit('no file under ' + sources)
print('wrote ' + str(written) + ' files under ' + output)
