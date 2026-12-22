#!/usr/bin/env python3
# newest_slot.py <command> [<argument>...]
# Runs the command with each argument that names a base's newest slot, <base's folder>/NEWEST alone or
# with a path after it, changed to name the slot the base's file newest names (slots.py), and ends as
# the command ends. An argument of a base with no such file stays as it is and names no folder.

import os
import re
import sys

import slots


def resolved(argument):
    named = re.match(r'^(.*)/NEWEST(/.*)?$', argument)
    slot = slots.newest(named.group(1)) if named else None
    return argument if slot is None else os.path.join(named.group(1), slot) + (named.group(2) or '')


command = [resolved(argument) for argument in sys.argv[1:]]
sys.stdout.flush()
os.execvp(command[0], command)
