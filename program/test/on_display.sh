#!/bin/sh
# on_display.sh run <program> [arguments]: runs the program on a virtual display of its own
# on_display.sh stays <program> [arguments]: passes when the program still runs 10 seconds after its start
# The display's server is gone when it returns. Without Xvfb it says that it needs it and exits with 77,
# which a test takes as its sign that it could not run.
command -v Xvfb > /dev/null || {
    echo "needs Xvfb, for a display of its own"
    exit 77
}
mode=$1
shift
case $mode in
    run|stays) ;;
    *)
        echo "on_display.sh: run or stays, not $mode" >&2
        exit 2
        ;;
esac

dir=$(mktemp -d)
# -noreset: a server that resets when its last client leaves drops a client that connects in that moment
Xvfb -noreset -displayfd 3 -screen 0 1280x900x24 -nolisten tcp 3> "$dir/display" 2> "$dir/log" &
server=$!

# the server writes its display's number once it takes connections
tries=0
while [ ! -s "$dir/display" ] && [ $tries -lt 100 ] && kill -0 $server 2> /dev/null; do
    sleep 0.1
    tries=$((tries + 1))
done
if [ ! -s "$dir/display" ]; then
    echo "on_display.sh: Xvfb gave no display" >&2
    cat "$dir/log" >&2
    kill $server 2> /dev/null
    wait $server
    rm -rf "$dir"
    exit 1
fi
display=:$(cat "$dir/display")

if [ "$mode" = run ]; then
    DISPLAY=$display "$@"
    ret=$?
else
    DISPLAY=$display timeout 10 "$@"
    if [ $? -eq 124 ]; then ret=0; else ret=1; fi
fi

# a display that doesn't open leaves no other trace than the server's log; a program that could not run
# has said what it needs last
[ $ret -ne 0 ] && [ $ret -ne 77 ] && cat "$dir/log" >&2


kill $server
wait $server
rm -rf "$dir"
exit $ret
