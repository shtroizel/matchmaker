#!/bin/sh
# shell_commands.sh <matchmaker> <base>: runs each of the shell's commands with -c on a base of the
# program's root and checks what each prints, in order. A command given too few values, or one that is no
# number, prints nothing.
exe=$1
base=$2
failed=0

# check <text> <command>...: what the commands print, after the echo of each, has a line with the text
check()
{
    text=$1
    shift
    out=$("$exe" -l "$base" -n "$@" 2>&1 | grep -v '^\$ ')
    if ! printf '%s\n' "$out" | grep -q -e "$text"; then
        echo "no '$text' from: $*"
        printf '%s\n' "$out" | head -20
        failed=1
    fi
}

# quiet <command>: the command prints nothing
quiet()
{
    out=$("$exe" -l "$base" -n -c "$1" 2>&1 | grep -v '^\$ ' | grep .)
    if [ -n "$out" ]; then
        echo "'$1' printed:"
        printf '%s\n' "$out" | head -20
        failed=1
    fi
}

check '^       \[ *0\], length\[ *[0-9]*\] :  ' -c ':it 0 1'
check ' pos ([0-9]*):  ' -c ':pos the'
check ' syn:  ' -c ':s the'
check ' ant:  ' -c ':a the'
check '^       \[ *[0-9]*\], length\[ *0\]  .* has [0-9]* characters$' -c ':itl 0 1'
check '^ *[0-9]* letter terms begin at index \[ *[0-9]*\] with a count of: [0-9]*$' -c ':len'
check '^   \*\*\* has the following embedded terms: \*\*\*$' -c ':e 0'
check '^The number of books in the library is: [0-9]*$' -c ':books'
check '^Reading book \[0\]\.\.\.$' -c ':book 0'
check '^index within parent: ' -c ':p 0 0 0 0'
check "^\\* $base " -c ':bases'
check "^the base $base is open$" -c ":base $base"
check "^base  *$base$" -c ":about $base"
check '^  ----> ' -c ':loc 0'
check '^:go has nothing to open in this run$' -c ':go'
check '^completion ([0-9]*) :$' -c '!the'
check '^       \[[0-9]*\], length\[[0-9]*\] :  .the. $' -c 'the'
check '^       \[[0-9]*\]' -c ':bogus'

for command in ':it' ':it 0' ':it x 1' ':it 0 x' ':pos' ':s' ':a' ':itl' ':itl x 1' ':e' ':e x' ':book' \
    ':book x' ':p 0 0 0' ':p 0 0 0 0 0' ':p x 0 0 0' ':loc' ':loc x' ':base' ':about' ':help'
do
    quiet "$command"
done

# :q ends the commands, so the lookup after it never runs
out=$("$exe" -l "$base" -n -c ':q' -c 'the' 2>&1)
if printf '%s\n' "$out" | grep -q 'length\['; then
    echo "a command ran after :q"
    failed=1
fi

exit $failed
