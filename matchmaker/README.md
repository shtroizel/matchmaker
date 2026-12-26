# MATCHMAKER
matchmaker is a C library of compiled english-language words, phrases and books<br>
<br>
* matchmaker provides a large array of elements referred to here as "terms"<br>
* terms may be words, compound words, entire phrases, or a single symbol like "^"<br>
* terms are referenced by index, which is analogous to how a normal array works<br>
* the term, "term", is used loosly here for both the index and the word or phrase obtainable from it<br>
* there are mm_count() terms accessible with indexes in the range of 0..(mm_count() - 1)<br>
* mm_lookup() will get you an index from a string<br>
* mm_at() will get you a string from an index<br>
* all strings used by matchmaker are ascii null-terminated byte-strings<br>
* all strings returned by mm_at() are static<br>
* actually, everything retrieved by matchmaker is static<br>
* all matchmaker functions avoid dynamic memory allocation - always.<br>
* deleting matchmaker data will result in self-inflicted pain and suffering (avoidance recommended)<br>
<br>
* books are made up of dictionary terms (as indexes) organized within paragraphs and chapters<br>
* like dictionary terms, books are also referenced by index<br>
* there are mm_book_count() books accessible with book indexes in the range of 0..(mm_book_count() - 1)<br>
* books contain chapters that are accessed in a similar way<br>
* chapters contain paragraphs that are accessed in a similar way<br>
* finally, paragraphs contain words that are accessed in a similar way<br>
* indexes for book, chapter, paragraph and word can be used to retrieve dictionary indexes (terms)<br>
<br>
* terms are smart and know things like who their synonyms are<br>
* terms that are compound words or phrases know who their embedded words are<br>
* terms sometimes know their parts of speech<br>
* most terms know every location within every book that they are used in<br>
* all of this data including book locations is static and accessible in O(1) time<br>
<br>
* matchmaker avoids exposing any custom data types in its interface<br>
* matchmaker does just fine using the built in types only (int, char, etc)<br>
* matchmaker only has one header file: <machmaker/matchmaker.h><br>
* matchmaker.h is where to go to learn about all the cool matchmaker functions<br>
[include/matchmaker/matchmaker.h](include/matchmaker/matchmaker.h) <br>

## dependencies
the matchmaker library relies only on standard C/C++ libraries for its implementation<br>
for building however, matchmaker requires cmake (3.21 or newer), ninja, python and a C++ compiler that
can build LLVM; the first build needs the network or a downloaded LLVM source release (see the pinned
toolchain below). build_and_install.py -S skips the toolchain and builds with the system compiler<br>
with ninja installed, builds use it and link only as many leaf libraries at once as fit in half of the
machine's memory (a complete build's links need about 10 GB each with gold, 9 GB with lld, 7 GB with mold
and 14 GB with GNU ld)<br>
builds link with the toolchain's lld (with -S, gold when it is installed); build_and_install.py
--linker=gold (or lld, mold, or default for the compiler's own) picks another<br>

## clone and initialize
* the README at the top of the repository says how to clone and how to initialize the submodule
* the commands below are run from the top of the repository, where `scripts/` holds the build
  scripts; a path that begins `data_reader/` here is one inside this folder, `matchmaker/`

## build and install
```
scripts/build_and_install.py -h
```
the script builds the program first, into a root (the README at the top of the repository says which),
and the program then builds the library, as the examples below ask for it. The script reads the options
its usage lists and hands every other argument to the program: `<root>/bin/matchmaker -h` lists the
options of a library's build. Before it builds anything, the script names the arguments it hands over

the program builds a library from the source it carries, which it writes read-only into the folder
`source` of the base's build directory, so a compiler's message names a file there. A change goes into
the repository's file: the script's next run builds the program with it, and the program then builds
the library from it

### example: entire dictionary
```
scripts/build_and_install.py --bake=all
```

### example: "quick" build
```
scripts/build_and_install.py --bake=q
```

### example: another root
```
scripts/build_and_install.py --root=~/roots/2026-12-21 --bake=all
```

### the three ways to build
```
scripts/build_and_install.py --bake=<base>     # from nothing: removes the build directory first
scripts/build_and_install.py --bake=<base> -r  # incremental: goes on with the build directory
scripts/build_and_install.py --bake=<base> -f  # incremental, and reads the data again
```
`-r` (`--incremental`) compiles what is out of date. `-f` (`--fresh-data`) also runs the importers, the
bake and the data reader again and compiles what they wrote anew, which is how a change to the data or to
the data reader gets into the library.

### where a base lies
`--bake=<base>` builds the base of that name in its root, in `<root>/bases/<base>`:
* `build` is its build directory, which keeps the basespec it builds as `build/basespec`
* `A` and `B` are its slots, each an install whole: `include` and `lib`, the basespec beside the library
  as `lib/matchmaker/basespec`, and the file `about`
* `newest` is a file of one line that names the slot baked last

Every bake, with `-r` and `-f` too, installs into the slot `newest` doesn't name and names it there once
the slot is whole. So the base a program has open is never written, a bake that is stopped leaves
`newest` and its slot as they were, and the slot before stays the way back: write its letter into
`newest`. What the slot held, the base of two bakes before, is removed before the install, so a slot
holds what its bake installed.

`about` is matchable text that says what the base in a slot is: the basespec, each dataset with the SHA-256
of the dataset as it was baked, and as attributes the engine's version and commit (`engine_version`,
`engine_commit`, with a `+` after the commit when the tree held changes), the toolchain that built the
base (`toolchain`, `system` for the system compiler), the compiler's kind and version (`compiler`,
`compiler_version`, as CMake names them: `GNU` and `11.4.0`), the settings that make the base what it
is (`debug`, `export`, `leaf_budget`, `array_budget`, `array_form`) and the time of the bake as UTC
(`baked`). The budgets are the ones the data was read with, which the build's workspace keeps in its
file `budgets`: a bake that goes on with `-r` reads no data, so budgets given with it change nothing.

### moving a root
A root can be moved. The program finds its root from where it lies, and no file that a run reads names
the root's place, so what the root holds goes on where it now lies:
* the program starts on each base as before: `-l` with the library of a slot
* `--bake=<base>` alone bakes from nothing, as it does anywhere, and makes the base's build directory
  anew
* `--bake=<base> -r` and `-f` stop at CMake until then, since CMake's cache keeps the place a build
  directory was made in
* the script builds the program again: it removes `<root>/build`, which was made in the other place

### the root's data
A build reads the data of its root, `<root>/data`, and no other. The script hands the program
`--fill=<repository>/matchmaker/data_reader/data` with each library's build, and the program fills the
root's data from that folder first:
* a file comes in where the root has none of its name, or one with other bytes, so a change of the
  tree's data reaches the root at the next build
* a basespec, a file of the folder `basespecs`, comes in only where the root has none of its name: a basespec
  changed in the root stays as it is, and the program names it when the tree's differs
* everything else the root holds stays, a dataset of your own at the top of `<root>/data` among it
* a name that begins with a dot is no data: a fill leaves it behind, and a build reads none

`<root>/bin/matchmaker --fill=<folder>` fills from any folder that holds data this way, another root's
`data` among them. A file that the tree's data no longer has stays in a root filled before, until it is
removed there.

### datasets and forks
A dataset is a file of matchable text with a `contributions` matchable: a word per line with its parts of
speech, flags, synonyms and antonyms. The importers write most datasets from the sources of
`data_reader/data`. A file at the top of `data_reader/data` is a dataset written by hand, as `shtroizel`
is, and the build bakes it beside the ones the importers write. So is a file at the top of `<root>/data`,
which a fill leaves there.

A fork is a dataset written as changes to another, its parent. It names the parent and the SHA-256 of the
parent's dataset, gives words and values in its `contributions` and takes them away in its `corrections`,
a matchable with the same properties:
```
# matchable text 1
# the entries COMPOUND.TXT holds damaged, read in Mac Roman
attribute dataset moby-word-compound-fixed
attribute parent moby-word-compound 263b955a5a280878c6cf0259f2be1bfb05f55548672498cae61195835d6b8336
...
matchable corrections
...
P°P
P°p
```
* a correction with no values removes its word, a `1` removes that flag or part of speech, and a link
  removes the link both ways, listed from both of its words
* the build stops at a correction that removes nothing from the parent, at a value the fork both gives
  and takes away, and at a parent whose SHA-256 has changed, so a fork is checked again whenever its
  parent changes
* the parent of a fork can be a fork, and the build bakes the parent first
* the baked fork holds the parent's words in order less the ones removed, then the fork's new words

`moby-word-compound-fixed` is the first fork: it removes six entries that the source of
`moby-word-compound` holds damaged, and the basespecs name it in place of its parent.

### basespecs
A base specification, basespec for short, names the datasets and the books a library, its base, is
built from, and `--bake` takes its name: the name of its file in the root's data,
`<root>/data/basespecs`. `data_reader/data/basespecs` holds two, which a fill brings into the root:
* `all`: every dataset adds its words, and the Fallows thesaurus adds its links to them
* `q`: the Crumbs book and its hints supply the words and every dictionary annotates them, a small
  library that builds quickly

A basespec is a file of matchable text with an entry per line, the name of a dataset or of a book (`crumbs`
is the Crumbs book), in the order the entries are read in:
```
# matchable text 1
attribute base q
matchable basespec
  names strings
  property int8_t annotate_only
  property int8_t wall
shtroizel
crumbs
crumbs-hints  wall=1
moby-thesaurus  annotate_only=1
```
* a dataset marked `annotate_only=1` adds no word: it gives its parts of speech, flags and links to the
  words the other entries supply
* the words of a dataset marked `wall=1` take links from it alone
* the entries that add words are read first, in listed order, and then the ones that only annotate; a
  word's synonyms and antonyms come in the order of the datasets that give them
* a basespec names each entry once, as a dataset lists each word once: the data reader stops at a line that
  names one again and says the line's number
* a basespec names a fork in place of its parent: the build stops at a basespec that names a dataset beside a
  fork of it, whose corrections it would undo, and names both

A basespec of your own starts as a copy of one of these under another name in
`<root>/data/basespecs`, where a fill leaves it as it is, and `--bake=<that name>` builds its base
beside the others. A name that the script finds neither in the root's data nor in the data a fill
brings stops it before it builds anything, and it names the basespecs that come with matchmaker. The
build directory keeps its basespec, so `-r` and `-f` go on with that one, whatever the root's data
holds under the name by then, and the program says so when the two differ.

### the pinned toolchain
matchmaker is built by one pinned compiler: the clang, lld and libc++ of LLVM 23.1.6. The first build
into a root downloads the LLVM source release, checks it against the pinned sha256 and builds it with the
system compiler, once per root, into `<root>/toolchain/` (about 7 CPU hours, 16 GB of memory at 12
jobs, 6 GB of disk while building and 3 GB after). Every later build into that root reuses it.
```
scripts/build_toolchain.py                                  # build it ahead of time
scripts/build_toolchain.py --tarball=<LLVM source release>  # from a release already downloaded
ln -s ~/shtroizel/toolchain <another root>/toolchain        # share it with another root
```
a toolchain that is there is taken as it is, and so is a link to one. The toolchain builds the program,
matchable with its tests, the data reader and the libraries. libc++ is linked into each library, so a
base needs no C++ runtime beside it and loads into programs built with any compiler. The tests a bake
is given with `--tests=<dir>` build with the system compiler. `scripts/build_and_install.py -S` builds
with the system compiler in place of the toolchain

### example: loading units of words at run time
```
scripts/build_and_install.py --bake=all -e
```
`-e` exports every symbol and installs a header per leaf holding only its type, under
`include/matchmaker/leaf_types/`, with `leaf_list` there naming each leaf and its first word in term
order. A word belongs in the last leaf whose first word is not after it. A unit of words grows that leaf
with GROW_MATCHABLE and is compiled with:
* `-DMATCHABLE_UNLOADABLE -DMATCHABLE_OMIT_BY_INDEX -fPIC -shared` and the leaf's type header
* the compiler the library was built with: the pinned toolchain with `-stdlib=libc++`, or with `-S` the
  system compiler (`-fno-gnu-unique` with GCC, so dlclose unloads it)

The program that loads units links matchmaker and exports its own symbols (`-rdynamic`), so the library,
the program and every unit share one copy of each leaf. Unloading a unit removes its words. Programs start
slower with `-e`. Example: test/mini_export/

## using matchmaker in your cmake project
just use find_package() like completable does:<br>
[../program/CMakeLists.txt](../program/CMakeLists.txt) <br>

## current progress and direction
* matchmaker currently supports several hundreds of thousands of symbols, words and phrases<br>
* support for books is new and experimental - the first book has just been added<br>
* recent addition of symbol-littered phrases exposed some lookup issues that have now been fixed<br>
* matchmaker currently uses poor and incomplete raw input data from free sources containing some misspelled words<br>
* matchmaker needs its own defined raw input data format as a basis for many fixes to the poor data problem<br>
* the scalability of book support is unknown - more need to be added to see how things break<br>

## donating to this project
donations are greatly appreciated, thank you!<br>
* monero: 4BETuKtvLjkT7VBW85HLJ1XPqhr1TqQj11UmEMnphgG4DzNtSgJmK8b3ZmTudnbbjf7oHfNpCPxDG3BWnmVSCrtrNXMnhyv<br>
