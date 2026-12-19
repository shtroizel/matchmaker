#!/bin/sh
# on_display.sh run <program> [arguments]: runs the program on a virtual display of its own
# on_display.sh stays <program> [arguments]: passes when the program still runs 10 seconds after its start
# Exits with 77 (skip) when xvfb-run is missing.
command -v xvfb-run > /dev/null || exit 77
mode=$1
shift
case $mode in
    run)
        exec xvfb-run -a "$@"
        ;;
    stays)
        xvfb-run -a timeout 10 "$@"
        test $? -eq 124
        ;;
    *)
        echo "on_display.sh: run or stays, not $mode" >&2
        exit 2
        ;;
esac
