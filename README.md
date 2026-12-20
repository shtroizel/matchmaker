# matchmaker
the matchmaker library, and diggable, the program that reads its books and looks up their words<br/>
this repository holds the library, the program and what both are written with:

* `matchmaker/` is the library: a C library of compiled english-language words, phrases and books
  (see `matchmaker/README.md`)
* `program/` is the program, a folder for each of its layers:
  - `common/` the code the layers share: the library's shim, the completion stack and the word filter
  - `shell/` the commands, without curses and without a window
  - `tui/` completable, the dictionary and the books as an ncurses terminal application
  - `gui/` diggable's own window, a graphical interface to the books
* `matchable/` is the library all of it is written with, a submodule
  (https://github.com/shtroizel/matchable)

one CMake project, `program/CMakeLists.txt`, builds two programs for now: `completable` from `shell/` and
`tui/`, and `diggable` from `gui/`. Each opens a matchmaker library while it runs, and `-l <library>`
names the one to open at start

this repository was three until lately, and its parts are still growing together: the build steps
below hold today and will change

## dependencies
* for matchmaker see `matchmaker/README.md`
* completable needs ncurses, and `-Dncurses=OFF` builds without it
* diggable needs fltk, 1.3 or 1.4, and `-Dfltk=OFF` builds without it

## clone and initialize
```
git clone https://github.com/shtroizel/matchmaker.git
cd matchmaker
git submodule update --init --recursive
```

## build and install
### matchmaker
matchmaker builds a base, the file that lists the datasets and the books a library is built from. The
base `q` is a small one that holds the Crumbs book: it builds quickly and the programs start quickly with
it (`matchmaker/data_reader/bases/all` builds the full library)
```
matchmaker/scripts/build_and_install.py -h
matchmaker/scripts/build_and_install.py --base=matchmaker/data_reader/bases/q
```
this builds in `matchmaker/build` and installs to `matchmaker/install`. Every matchmaker installs under
the same names, so give each base its own `-b` and `-i`

### completable and diggable
```
program/scripts/build_and_install.py -h
program/scripts/build_and_install.py
program/install/bin/completable -l matchmaker/install/lib/matchmaker/libmatchmaker.so
program/install/bin/diggable -l matchmaker/install/lib/matchmaker/libmatchmaker.so
```
without `-l` completable starts at its matchmaker tab: type a folder there and choose a library in it,
and diggable starts with no library and its window shows no book. Always run the installed diggable:
running it from the build directory is not supported

### diggable's pictures
the pictures of the Crumbs book lie in a repository of their own, through Git LFS:
```
git clone https://github.com/shtroizel/matchmaker-datasets.git
```
these steps build both programs and install the pictures with diggable:
```
cmake -S program -B program/build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$PWD/program/install \
    -Ddiggable_images=<matchmaker-datasets>/crumbs/images
cmake --build program/build
cmake --install program/build
```
without `-Ddiggable_images` diggable is built and installed with no picture

## using the programs
* completable: press `$` for its shell, or see `program/install/bin/completable -h`
* diggable: the "Book Viewer", the "Term Viewer" and the "Location Viewer" are its three columns. Type
  into the white input area for completions, and type `~~~` to browse the pictures

## tests
```
cmake -S matchmaker/test -B <build dir> && cmake --build <build dir> && ctest --test-dir <build dir>
cd program/build && ctest
```
the program's tests that need a library load `matchmaker/install`'s, or the one
`-Dtest_library=<libmatchmaker.so>` names, and are left out without one. completable's curses tests
need the Python `pyte` module, and diggable's tests `xvfb-run`; each is skipped without it

## releases
versions and changes are in `CHANGELOG.md`. diggable's release `4966-1`, with its AppImage, stays where
it was made: https://github.com/shtroizel/diggable-archive/releases

## license
BSD 3-Clause, see `LICENSE`
