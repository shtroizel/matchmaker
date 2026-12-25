#!/bin/sh
# run_test.sh reads|writes <test> <command>...
# run_test.sh loads <test> <base's folder> <command>...
# Runs the command of one test of the root this script is installed in, as <root>/tests/tools/run_test.sh,
# and keeps what the command prints in <root>/tests/<test>/log/output, which it prints once the command has
# ended. It ends as the command does.
#   reads   the test writes nothing into a root: the command starts in the root, where the program is
#           bin/matchmaker
#   writes  the test gets a root of its own, <root>/tests/<test>/work, made anew: the root's program is a
#           hard link in its bin, a copy where no link can be made, and the root's toolchain a link. The
#           command starts there, where the program is bin/matchmaker again
#   loads   the test opens a base: it gets a root of its own as one that writes does, with the base's
#           folder linked into its bases under the folder's own name
kind=$1
test=$2
shift 2
case $test in
    '' | . | .. | */*)
        echo "run_test.sh: a test's name is the name of its folder in a root's tests, not '$test'" >&2
        exit 2
        ;;
esac
tests=$(cd "$(dirname "$0")/.." && pwd -P) || exit 1
root=$(dirname "$tests")
own=$tests/$test


rm -rf "$own/log" "$own/work"
mkdir -p "$own/log" || exit 1
case $kind in
    reads)
        cd "$root" || exit 1
        ;;
    writes | loads)
        mkdir -p "$own/work/bin" || exit 1
        ln "$root/bin/matchmaker" "$own/work/bin/matchmaker" 2> /dev/null ||
            cp -p "$root/bin/matchmaker" "$own/work/bin/matchmaker" || exit 1
        if [ -e "$root/toolchain" ]; then
            ln -s "$root/toolchain" "$own/work/toolchain" || exit 1
        fi
        if [ "$kind" = loads ]; then
            base=$1
            shift
            mkdir "$own/work/bases" && ln -s "$base" "$own/work/bases/$(basename "$base")" || exit 1
        fi
        cd "$own/work" || exit 1
        ;;
    *)
        echo "run_test.sh: reads, writes or loads, not $kind" >&2
        exit 2
        ;;
esac

"$@" > "$own/log/output" 2>&1
status=$?
cat "$own/log/output"
exit $status
