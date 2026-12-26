# matchmaker
the matchmaker library, and the program that reads its books and looks up their words<br/>
this repository holds the library, the program and what both are written with:

* `matchmaker/` is the library: a C library of compiled english-language words, phrases and books
  (see `matchmaker/README.md`)
* `program/` is the program, a folder for each of its layers:
  - `common/` the code the layers share: the library's shim, the completion stack and the word filter
  - `shell/` the commands, without curses and without a window
  - `tui/` the terminal windows: the dictionary and the books, drawn with ncurses
  - `gui/` the window, a graphical interface to the books, drawn with FLTK
  - `driver/` the driver, for every layer to use: it builds a library, which is a bake, from the
    engine's source, what a bake reads of matchable and of the library. The program carries that source
    inside it, and the driver writes it into the build directory
* `matchable/` is the library all of it is written with, a submodule
  (https://github.com/shtroizel/matchable)

one CMake project, `program/CMakeLists.txt`, builds the program, `matchmaker`. It opens a base, a
matchmaker library of its root, while it runs: `-l <base>` names the one to open at this start, and a
start that names none opens the base chosen last. The programs completable and
diggable are its layers now: `matchmaker --tui-only` is what completable was, and `matchmaker` with a
display is what diggable was

this repository was three until lately, and its parts are still growing together: the build steps
below hold today and will change

## dependencies
* for matchmaker see `matchmaker/README.md`
* the terminal windows need ncurses, and `-Dncurses=OFF` builds without them
* the window needs fltk, 1.3 or 1.4, and `-Dfltk=OFF` builds without it

## clone and initialize
```
git clone https://github.com/shtroizel/matchmaker.git
cd matchmaker
git submodule update --init --recursive
```

## build and install
one script, `scripts/build_and_install.py`, builds into a root, the one folder a build installs into:
* `~/shtroizel`
* `~/shtroizel-development/<the worktree's folder name>` when the script lies in a linked git worktree
* the folder `--root=<folder>` names

the script's first line says which root and why

### the program
```
scripts/build_and_install.py -h
scripts/build_and_install.py
~/shtroizel/bin/matchmaker
```
the script builds the program first, in `<root>/build`, and installs it as `<root>/bin/matchmaker`. The
pinned toolchain builds it, as it builds the library. A root's first build builds the toolchain into
`<root>/toolchain`, once, in about 7 CPU hours, and `-S` builds everything with the system compiler in
its place (see `matchmaker/README.md`). A root can be moved, and what it holds goes on where it now
lies (see "moving a root" there). A root holds the program of the tree that built last: where another
source tree built it, as a second clone or a clone that was moved, the script says so, removes
`<root>/build` and builds the program again. The script hands each `-D<name>=<value>` to the
program's CMake as given: `-Dncurses=OFF` builds without the terminal windows and `-Dfltk=OFF` without
the window

### matchmaker
matchmaker builds a base, a library, from a base specification, a basespec: the file that names the
datasets and the books the library is built from. The basespec `q` is a small one that holds the Crumbs
book: its base builds quickly and the program starts quickly with it (`all` builds the full library)
```
scripts/build_and_install.py --bake=q
~/shtroizel/bin/matchmaker -l q
```
the script builds the program and hands it the rest of the command line, and the program builds the
base in its root: in `~/shtroizel/bases/q/build`, installed into a slot of `~/shtroizel/bases/q`, `A` or
`B`. The file `newest` there names the slot baked last, and the next bake installs into the other one,
so a base that a program has open is never written. The script reads the options its own usage lists,
and `~/shtroizel/bin/matchmaker -h` lists the ones of a library's build

a bake from nothing starts with matchable: it builds matchable with its tests in the base's build
directory and runs them there, and a test that fails stops the bake

a library is built from the data of its root, `~/shtroizel/data`. The script has the program fill it from
`matchmaker/data_reader/data` before each library's build (see `matchmaker/README.md`)

### starting the program
the program starts as `<root>/bin/matchmaker` and works on that root, the folder above its `bin`. Put
anywhere else, as in its build folder, it says so and ends, whatever its options: what is started is
what the install put into a root

with no option it opens the interface that was open when it last ended, when that can run, or else the
window when a display answers, else the terminal windows when a terminal is attached, else the shell,
reading commands from stdin. `--tui-only` starts the terminal windows and `--shell-only` the shell
alone; `-h` lists every option

`-l <base>` opens a base of the root for this start, by its name: `-l q` opens `<root>/bases/q`, the slot
its file `newest` names. In the shell `:bases` lists the root's bases, each with when it was baked and
the engine's version, `:about <base>` prints everything the `about` of one says, its datasets too, and
`:base <base>` opens one and keeps it as the base chosen last, the one line of `<root>/state/chosen`: a
start with no `-l` opens that base. With no base open the window shows no book, and the terminal windows
start at their matchmaker tab, where "bases" lists the root's bases as `:bases` does: arrow up and down
select a base, and Return opens it and keeps it as the base chosen last. Under it "about" holds what
`:about` prints for the base selected; arrow left and right move between the two windows, and "about"
scrolls as the active one.
Run the installed matchmaker for the window's pictures

### the window's pictures
the pictures of the Crumbs book lie in a repository of their own, through Git LFS:
```
git clone https://github.com/shtroizel/matchmaker-datasets.git
```
this builds the program and installs the pictures with it, into `<root>/share/diggable/images`:
```
scripts/build_and_install.py -Ddiggable_images=<matchmaker-datasets>/crumbs/images
```
without `-Ddiggable_images` the program is built and installed with no picture

## using the program
* F2 goes to the shell, F3 to the terminal windows and F4 to the window, each when it can run in this
  run: the shell and the terminal windows on a terminal, the window when a display answers. `$` goes
  to the shell as F2 does, and in the shell `:go words` and `:go books` go to the other two, as F3 and
  F4 do; `:go` alone lists what can open. Each comes back as it was left. Closing the window quits the
  program, as Esc does in the terminal windows and `:q` in the shell
* the terminal windows: F5 shows the filter, and `,` the help
* the window: the "Book Viewer", the "Term Viewer" and the "Location Viewer" are its three columns. Type
  into the white input area for completions, and type `~~~` to browse the pictures
* in both, `\` then a key types that key, even one that does something else there, such as `$` or `,`
  in the terminal windows and `!` in the window
* with no option, the program opens the interface that was open when it last ended, when that can run
  now. It keeps that in `settings`, a matchable text file in its root, such as
  `~/shtroizel/settings`. `-s`, `--tui-only` and `--shell-only` choose for themselves, and `-c` saves
  nothing

## tests
```
cmake -S matchmaker/test -B <build dir> && cmake --build <build dir> && ctest --test-dir <build dir>
~/shtroizel/bin/matchmaker --test
ctest --test-dir ~/shtroizel/build
```
the first line is the engine's suite. The second runs a root's tests, which the program's install
puts into `<root>/tests`: `CTestTestfile.cmake`, which ctest reads there, and, in `tools`, what the
tests start, so running them compiles nothing. `--test=<which>` runs the tests of a label or the
test of that name, `--tests` lists them with their labels, and `-j` says how many run at once.
`--test` exits with 0 when every test ran and passed, 1 when one failed, and 2 when none failed and
some could not run; it names each of those with what it needs. A test's output is kept in
`<root>/tests/<test>/log/output`.
A test that writes works in a root of its own, `<root>/tests/<test>/work`, which is kept when the
test failed. ctest runs the tests, 3.21 or newer. The third line runs the tests that need the source
tree, in the program's build folder: builds with other switches, and the engine's source the driver
carries, held against the tree's

the root's tests that open a base open the one `-Dtest_base=<a base's folder>` names, such as
`~/shtroizel/bases/q`, each in a root of its own where that folder is linked in, and are left out
without one. The script hands the `-D` to the program's CMake, and `<root>/build` keeps it. The
terminal windows' tests need the Python `pyte` module, and the window's tests `Xvfb`; without it each
counts as not run


## releases
versions and changes are in `CHANGELOG.md`. diggable's release `4966-1`, with its AppImage, stays where
it was made: https://github.com/shtroizel/diggable-archive/releases

## license
BSD 3-Clause, see `LICENSE`
