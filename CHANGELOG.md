# Changelog

All notable changes to the matchmaker library and to the programs completable and diggable are listed
here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/spec/v2.0.0.html), with one version for all of it. The first
number changes exactly when bases built before can no longer be loaded, the second for what is new and
keeps them, the third for fixes. A removed command, option, or function raises the second number and is
listed under Removed. An entry that begins "completable:" or "diggable:" is that program's, and every
other entry is the library's. Each release is tagged vX.Y.Z.

## [Unreleased]

### Added
- A root, the one folder a build installs into. build_and_install.py builds into `~/shtroizel`, into
  `~/shtroizel-development/<the worktree's folder name>` when it lies in a linked git worktree, or into
  the folder `--root=<folder>` names. Its first line says which root and why, and it stops at a root it
  can't write. It builds the program first, in `<root>/build`, with the build's one compiler (the pinned
  toolchain, or the system's with `-S`), and installs it as `<root>/bin/matchmaker`. A program built in
  another place, as in a root that was moved, from another source tree, as by a second clone or a
  clone that was moved, or with another compiler than the run's is removed with its build directory
  and built anew, and the script says which (root_moved, root_other_tree, root_compiler_switch)
- The driver's library, `program/driver/`, which links none of the program's interfaces. It carries the
  engine's source inside the program: what a bake reads of matchable and of the library, its reader and
  its importers, with matchable's tests and the license of each, and without data, the library's tests
  and the program's own source. A build
  takes in a file that changed, and one that joined or left a carried folder. The driver writes that
  source into a folder: a file whose bytes the folder holds is left untouched, every other is written
  read-only, and what the program doesn't carry is removed, a link among it without being followed.
  `program/common/` is a library of its own, which the shell and the driver link (engine_source tests)
- The program builds a library, a bake: `--bake=<base>` asks for one (below), and `matchmaker -h`
  lists a bake's options with their usage. The driver writes the engine's source the program carries
  into `source` of the base's build directory and builds matchable, the data reader, the importers and
  the libraries from there with the commands build_and_install.py ran, so a bake reads no tree of
  source (mini_no_tree). A program the pinned toolchain built bakes with
  that toolchain, which it finds by name in its root, and `-S` bakes with the system compiler; a program
  the system compiler built says so and bakes with `-S` alone. `--tests=<dir>` names a CMake project of
  tests that a build from nothing builds and runs first, with the system compiler and every label but
  mini_build (tests_before tests)
- `--data-dir=<dir>` in data_reader/scripts/build_and_install.py: the folder that holds the data. The
  data reader's build unpacks each archive it finds there (`.zip`, `.tar.gz`) into its install, in the
  folder the archive lies in, and installs every other file beside them. A name that begins with a dot
  is no data and is left out
- `--fill=<folder>` in the program fills the data of its root, `<root>/data`, from a folder that holds
  data as a root keeps it, the sources as their archives and the basespecs in its folder `basespecs`. A file
  comes in where the root has none of its name or one with other bytes; a basespec only where the root has
  none of its name, and the program names a basespec of the root that differs from the folder's; nothing
  the root holds is removed; a name that begins with a dot stays behind. Each file is written beside
  its place and moved onto it. A bake reads `<root>/data` and no other folder, and says so when the
  root has none. build_and_install.py hands the data of its tree over as `--fill` with each library's
  build, so a change of the tree's data reaches the root at the next build (fill tests,
  mini_root_data)
- `--bake=<base>` in the program, and so in build_and_install.py, builds a base from a basespec of the
  root's data: the file of that name in `<root>/data/basespecs`. The base lies in the root, in
  `<root>/bases/<base>`: `build`, its build directory, the slots `A` and `B`, each an install whole,
  and `newest`, a file of one line that names the slot baked last. Every bake installs into the slot
  `newest` doesn't name and names it there once the slot is whole, so the base a program has open is
  never written, a bake that is stopped leaves `newest` and its slot as they were, and the slot before
  stays the way back. A bake removes what its slot held before it installs, so a slot holds what that
  bake installed. `-r` and `-f` take `--bake=<base>` with them and go on with that base's build
  directory and the basespec it keeps. A basespec the root's data doesn't hold stops the bake, which names the
  basespecs that are there, and build_and_install.py looks for the basespec, in the root's data and in the
  data a fill brings, before it builds anything (slot_check.py with mini_build and mini_rerun,
  mini_stopped, mini_folders, fill_no_basespec)
- A slot's file `about`, matchable text that says what the base in it is: the basespec, each dataset with
  the SHA-256 of the dataset as it was baked, and as attributes the engine's version and commit, the
  toolchain that built the base, or `system`, the compiler's kind and version, the bake's settings
  that make the base what it is (debug, export, the two budgets, the array form) and the time of the
  bake as UTC. The budgets are the ones the data was read with, which a build's workspace keeps in
  its file `budgets`, so a bake that goes on with `-r` and names others says the ones in force
  (mini_about, mini_system_about, mini_system_goes_on_about, mini_export_about)
- A root can be moved. No file that a run reads names the root's place: the program starts on its
  bases where the root now lies and bakes from nothing there. `-r` and `-f` stop at CMake, whose cache
  keeps the place a build directory was made in, until a bake from nothing has made the base's build
  directory anew, and the usage of `-r` and of `--root` says so (root_moved, options_usage_moved,
  options_usage_root_moved)
- A root's tests. The program's install puts tests into its root, `<root>/tests`:
  `CTestTestfile.cmake`, which ctest reads there, and the tools the tests start, in `tools`.
  `--test` in the program runs them and exits with 0 when every test ran and passed, 1 when one
  failed, and 2 when none failed and some could not run. `--test=<which>` runs a part, the tests of
  a label or the test of that name, `--tests` lists them with their labels, and `-j` says how many
  run at once. ctest runs them, 3.21 or newer, and starting them compiles nothing. A run says a line
  per test as it ends, then how many passed, failed and could not run, and names each test that
  failed or could not run again, the last with what it needs: the last line a test printed before it
  ended with 77. Each test starts through `tools/run_test.sh` in a root: one that only reads in the
  root itself, one that writes in a root of its own, `<root>/tests/<test>/work`, made anew at its
  start with the root's program as a hard link in its `bin` and the root's toolchain as a link. A
  test's output is kept in `<root>/tests/<test>/log/output` until its next run, and the root of a
  test that writes goes when the run ends, unless the test failed. `--test` and `--tests` are each a
  start of their own, without `--bake` (test_* tests)
- The program's tests are its root's tests: every test that starts the program, or a tool built with
  it, is installed into `<root>/tests` and starts the installed program, `bin/matchmaker` of the root
  it starts in. The tools are built with the program and installed into `<root>/tests/tools`. A test
  that starts an interface, which saves its settings into its root, gets a root of its own. The tests
  have labels, which `--test=<label>` takes: `tests`, `options`, `shell`, `common`, `bases`, `terminal`,
  `window` and `settings`. A test that needs `pyte` or `Xvfb` and finds none says what it needs and
  counts as not run. The tests that need the source tree stay ctest tests of the program's build
  folder, and what one of them starts of a build is what that build installed
- `-l <base>` in the program opens a base of its root by the base's name, the name of its folder in
  `<root>/bases`: the slot the base's file `newest` names. A start that can't open it says why in one
  line and ends with 1: the root has no base of that name, with the names of the bases it has, the base
  is not baked yet, or its library doesn't open (bases_opens, bases_refusals)
- The base chosen last. `:base <base>` in the shell opens a base of the root and writes its name as the
  one line of `<root>/state/chosen`, written beside its place and moved onto it; a start that names no
  base opens that one, and a first start opens none. `-l` is for the one start and leaves the file as it
  is. A start whose chosen base is gone or doesn't open says so in one line and goes on with no base
  open. A name `:base` can't open leaves the open base open. `:bases` lists the root's bases, one line
  each from the `about` of its newest slot: its name, when it was baked, the engine's version, and
  `debug` for a debug bake, with `*` before the open one; a base with no slot yet is `not baked`, and
  one whose slot has no `about` shows its name alone. A base opened in the shell while the terminal
  windows or the window are set aside is the one they go on with (bases tests, curses_base_from_shell,
  curses_base_closed_in_shell, window_base_from_shell)
- The terminal window "bases", on the matchmaker tab of the terminal windows. It lists the root's bases
  with the lines `:bases` prints, the base selected in its first row, and in a root with no base the
  line that says so. Arrow up and down move the selection, and Return opens the base selected and
  writes it as the base chosen last. A base that is not baked yet or doesn't open says why under the
  lines, with the line `-l` and `:base` say, until the selection moves. The window reads the bases when
  its tab opens, and its mark follows a base that the shell or the window opens or closes
  (bases_window tests)
- The terminal window "about", under "bases" on the matchmaker tab of the terminal windows, at the full
  width: "bases" takes the upper third of the rows the two share. It holds the whole `about` of the base
  selected in "bases", from the slot the base's file `newest` names: each attribute as its name and its
  value, then each dataset with its values, in the file's words and the file's order. A line longer
  than the window goes on in the next row. A base that is not baked yet, and one whose slot has no
  `about` that can be read, say so in one line. Arrow left and right move between the two windows, and
  as the active one "about" scrolls with arrow up and down, page up and down, home and end
  (bases_window_about, bases_window_own_about, bases_about)
- `:about <base>` in the shell prints the whole `about` of a base of the root, the open one or another,
  in the lines the terminal window "about" holds. It opens nothing and leaves the base chosen last as
  it is. A name the root has no base for says the line `:base` says for it (bases_about,
  shell_each_command, shell_help_lists_each_command)
- `-Dtest_base=<a base's folder>` in the program's CMake, as `<root>/bases/q`: the base the root's tests
  open. A test that opens it works in a root of its own, where that folder is linked into `bases`, and
  opens it by its name (run_test.sh's `loads`)
- A guard that tests start installed files alone. tests_start_installed, a test of a root, reads the
  root's own tests and fails when one names a file of the build folder that wrote them,
  or starts another way than through the root's `tools/run_test.sh` under its own name.
  tree_tests_start_installed does the same for the tests of the program's build folder, which work in
  `<build folder>/tree_tests` and may name that folder alone. `run_test.sh` refuses a test's name
  that is more than one name, before it makes that test's folder anew, and the program leaves what
  such a name leads to (tests_start_installed_catches_* and test_name_is_a_folder tests)
- A root's `CTestTestfile.cmake` names what lies in the root from the root, which it finds for itself:
  the build folder and, where it lies in the root, the library the tests load. No file of a root's
  tests names the place the root was made in, and a root that was moved runs its tests where it lies
  (root_moved, which now runs them there; mini_folders, which holds a root to its `tests`)



- version test: the program and the library name one version, and it is above the last release listed
  here while this file lists something removed since
- Base specifications. A base specification, basespec for short, names the datasets and the books a library,
  its base, is built from: a file of matchable text, as a dataset is, with one `basespec` matchable whose
  names are strings, an entry per line, the name of a dataset or of a book (`crumbs`, the Crumbs book), in
  the order the entries are read in, and a `base` attribute for its name. A dataset marked `annotate_only=1`
  adds no word and gives its parts of speech, flags and links to the words the other entries supply; the
  words of a dataset marked `wall=1` take links from it alone. data_reader/data/basespecs holds `all` (every
  dataset adds its words, and Fallows annotates them) and `q` (the Crumbs book and its hints add their
  words, and every dictionary annotates them). A basespec names each entry once: the data reader stops at a
  line that names one again and says the line's number.
- A build directory keeps the basespec it builds, as its file `basespec`: `-r` and `-f` go on with that
  basespec, and it is installed beside the library as `lib/matchmaker/basespec`
- `-r` (`--incremental`) in data_reader/scripts/build_and_install.py: go on with the reader's build
  directory and compile what is out of date. build_and_install.py passes it when it goes on with a
  build, so `-f` builds the data reader from what changed in its sources
- A build from nothing says which build directory it is about to remove, and that `-r` goes on with it
- A library can have no book: a basespec that names none builds, and its library answers every call
  (reader_writes_no_book, mini_no_book and mini_no_book_library)
- basespec tests: the two basespecs of data_reader/data/basespecs against the fixture data and its datasets,
  a basespec that marks two word lists of `all` to annotate, a basespec that declares one mark or none, and
  a refusal for each reason a file is no basespec the reader can take: other than the one matchable, names
  that are no strings, a property that is no mark, no `base` attribute, no entry, a mark that is no 0 or 1,
  a name that is neither a dataset's nor a book's (a folder of the data directory among them) or is both's,
  a mark on a book, and an entry listed twice. reader_refuses_basespec: data_reader stops at such a file
  before it writes anything
- options tests for `--bake` (a path, no name, a basespec neither the root nor the fill holds, `-r` and `-f`
  without it), for the long names of `-r` and `-f`, and for each option that is gone; program_alone tests:
  build_and_install.py without `--bake` builds the program alone and leaves a base's folder as it was;
  no_list_refuses tests: `-r` and `-f` stop at a build directory that keeps no basespec; fresh_start tests
  for the line a build from nothing says and the basespec it keeps; mini_basespec, mini_text_basespec and
  mini_q_basespec: a mini build keeps its basespec in its build directory and beside its library, through
  every run that goes on with it
- scripts/build_toolchain.py builds the pinned toolchain, LLVM 23.1.6 (clang, lld, the LLVM libraries,
  libc++, libc++abi and libunwind), once per root into `<root>/toolchain/`, under a name made of its
  version and settings: it downloads the source release (or takes `--tarball`), checks its sha256 and
  builds it with the system compiler. `--root=<folder>` names the root, with the defaults of
  build_and_install.py. A toolchain that is there is taken as it is, and so is a link to one, so a
  root shares another's toolchain through a link at `<root>/toolchain`
- `-S` (`--system-compiler`) in build_and_install.py builds with the system compiler in place of the
  toolchain, linking with gold when it is installed; mini_system tests check its library against
  mini_library
- toolchain tests for build_toolchain.py, and mini_toolchain, which checks that the toolchain compiled and
  linked each library of a mini build
- `-e` (`--export`) in build_and_install.py exports every symbol and installs a type header per leaf in
  `include/matchmaker/leaf_types/`, so units of words compiled with MATCHABLE_UNLOADABLE can be loaded and
  unloaded at run time. Programs start slower with it
- mini_export and mini_export_units tests (Linux): a mini build with `-e`, then two units loaded, unloaded
  and swapped on top of it
- mini_close and mini_system_close tests (Linux with glibc): the library of a mini build, opened and
  closed four times, unloads with its leaf libraries at each close and gives back the blocks it allocated
- Builds warn when a library's loaded sections pass 1.5 GiB, well before the 2 GiB that 32-bit offsets
  reach, and when the largest leaf library's link needs more than half of the machine's memory
- link tests: the link pool calculation and the library size warning
- `--linker=<linker>` in build_and_install.py (`MM_LINKER` in CMake) picks the linker for every library:
  gold, lld, mold, `default` for the compiler's own, or another name the compiler takes as `-fuse-ld=`.
  The configure stops when the compiler can't link with it
- link_refuses_unknown and options_linker_needs_name tests
- `--leaf-budget=<words>` in build_and_install.py (default 170): the most words in a leaf
- `include/matchmaker/word_order.h`: mm_word_key() and mm_word_less(), matchmaker's word order, and
  mm_word_key_compare() and mm_word_compare(), which compare words where they are
- mini_library_check fails when mm_lookup(), mm_lookup_any_case(), mm_complete() or mm_at() allocates
- mm_lookup_any_case(term, start, length) returns every case form of a term as one range
- `-e` installs `include/matchmaker/leaf_types/leaf_list`, each leaf's name and first word in term order,
  so a unit can find the leaf a word belongs in
- leaf_cuts and generator refusal tests, routing over leaf first words, and `--by-spelling` and
  `--no-checks` in mini_library_check with order tests (test/order.py) for a later sort order change
- mini_moved tests: the data reader run again (`-r -f`) on a mini build with book text moved compiles only
  the files of the generated arrays that hold the moved posts and their terms' locations, the library
  shows the text where it now is, and the fixture data brings the first library back
- `--check=<name>` in mini_library_check runs the one check named, so a check that finishes on a full-size
  library can run there alone; each check reports its problem count on standard error, and
  mini_library_one_check and mini_library_unknown_check test the option
- `--array-budget=<ints>` in build_and_install.py (default 1000000): the most ints in a compiled file of
  the generated arrays. The data reader cuts its arrays to fit, so each file compiles within bounded
  memory however many books there are. Arrays read an entry at a time come in units of a power of two of
  entries, locations in blocks of a power of two of terms, and a book's chapters in groups of a power of
  two of chapters that the book's own sizes decide; a term or a chapter over the budget gets a file to
  itself
- array_cuts tests for the cut rule, mini_array_units for the cut of a mini build, and mini_recut tests:
  the reader run again with another budget compiles the generated arrays again and no leaf, and the
  library answers as before
- relations tests for reading each term's links from the generated arrays, mini_leaf_headers (no leaf
  header holds a link from a word to other words) and mini_added tests: a mini build from the
  fixture data with one more word has the same header for every leaf but the word's own, and every link
  on the terms where they now are
- mini_removed tests: the data reader run again (`-f`) on that build with the word taken out compiles
  the word's leaf and a block of the ordinal summations again, and none of libmatchmaker's own sources
  but its tables, and gives back the library built without the word
- arrays test: libmatchmaker gives each generated array and each shift the ints of its own file
- mini_build_compiles finds each source of the libraries compiled once, each leaf among them.
  mini_folders and mini_q_folders: a mini root holds what a root holds, its base's folder the build
  directory, `newest` and the slots, and a slot an install whole with `about`.
  generator_keeps_arrays: generate_code.py removes the source and the symbols header of a leaf that is
  no longer listed and keeps what the data reader wrote beside them
- mini_stopped: `-r` on a mini build compiles nothing; `-r -f` is stopped while the data reader runs,
  and neither `-r -f` nor `-r` after it compiles a source of the library; `-r` writes an edited leaf
  table again and compiles it alone; `-f` compiles the one source of the data reader whose object is
  gone, and nothing else. mini_stopped_fresh: `-r` after a build that starts fresh was
  stopped there runs the data reader. generator_keeps_arrays also finds the leaf table left alone by
  a run for the same leaf list. options_refuse_l and options_refuse_retain_leaves
- reader_round_trip tests: each leaf header the data reader saves, loaded with MatchableMaker and
  saved again, is the same file byte for byte, for the fixture's small leaves and for one leaf of every
  fixture word, whose header grows its type as a full build's do. leaf_round_trip_check runs the same
  on any build's leaf headers
- reader_header: the leaf list and the leaf header the data reader saves for a few words added as
  its tasks add them, byte for byte. A word of two sources has the parts of speech of both and its flags
  in the order the sources set them, and a source that only annotates adds no word
- The data reader's word table answers lookups as the library does, an index being a word's place in
  term order: its count, the word at an index, the index of a word or the index it would have, and the
  case forms of a word. Saving takes the words in that order from the table, and the tasks after saving
  take each term's index from it
- reader_lookups: the word table passes the lookup checks mini_library_check runs on a library, which
  test/lookup_checks.h holds for both, and it has the terms of the mini library's dump at the dump's
  indexes. reader_saved and reader_full find the table in strict term order with each word looking
  itself up
- The `lookup` check of mini_library_check: a lookup gives the first index whose term is not before the
  word, and finds the word only when it is the term there
- `-DMINI_BUILD_JOBS=<n>` sets the -j of each mini build in the test suite (default: the processor count)
- `--array-form=<binary|text>` in build_and_install.py (`ARRAY_FORM` in CMake): the form the generated
  arrays are compiled in. In the binary form, the default, the data reader writes each file's ints in
  this machine's byte order to `<name>.bin`, and a one-line `<name>.cpp` defines the array from it with
  the assembler's `.incbin` (ELF targets). The text form writes C++ arrays of ints as before. Both forms
  cut the arrays into the same files. The configure stops when the compiler can't assemble the binary
  form, naming `--array-form=text`, and when the data reader wrote the other form (`-r` without
  `-f`). An install records its form as `matchmaker_ARRAY_FORM` in matchmaker-config.cmake
- arrays_binary (the arrays test in the binary form, with both forms written by the reader's writer),
  array_form tests for the configure's checks, mini_array_form, and mini_text and mini_system_text:
  the reader run again in the text form, with the toolchain and with `-S`, compiles every array source
  again and no leaf, and the library answers as before
- embedded_split test: the data reader's split of a term into embedded terms on small
  dictionaries, with its lookups counted. The fixture has jig-saw, and mini_library expects [jig, -, saw]
- mini_api test: the functions the installed matchmaker.h declares are the ones the library exports, and
  the ones test/fixtures/api lists; mini_array_units fails on unit files of a kind it wasn't given
- data_reader/importers: import_datasets writes each source file as a dataset, the form the data readers
  are to read in place of the sources, in a file of the dataset's name. A dataset is matchable text with
  one `contributions` matchable: a word per line with its parts of speech, its flags and its synonyms
  and antonyms by spelling, under attributes that give the dataset's name, its title, its author,
  where its data came from and its license, each of the last four left out when it isn't stated. A
  dataset's name is for lists and commands, lower case with hyphens after the work's title
  (`moby-word-crosswords-delta`), and its title is what people read (`Moby Word II: Official
  Crosswords Delta`). A dataset declares every word it names: each synonym and antonym is a word of
  the same dataset, held by MatchableMaker as the name of that word's variant, so a dataset saved as a
  header links its words with grab(). There are fifteen: one per 3201 word list, the Moby thesaurus
  (3202), the Moby parts of speech (3203), Fallows (51155, in lower case), the Crumbs hints, and the
  words of their definitions. A dataset lists its words in the order its source first names them; the
  thesaurus lists its keys first, in the order of their lines, so two keys that mean one word of a
  dictionary give it their lists in that order. Each importer's header adds the datasets it writes, so
  a new importer is its own header and source, and import_datasets writes and lists the datasets in the
  order of their names. The test suite builds it
- A dataset is UTF-8 and holds its source's words outside ASCII too. Each source is read as UTF-8 unless
  its importer states an encoding (Mac Roman for COMPOUND.TXT and mobypos.txt, code page 437 for
  NAMES.TXT), and a source with bytes outside its encoding stops the import with the line named. So
  does a spelling with a control code, and a line of mobypos.txt whose codes for the parts of speech
  aren't printable ASCII. The data readers keep to printable ASCII as before, so the library holds the
  same words
- importers tests: each importer's rules on small inputs, every character of each encoding, the datasets
  written from the reader fixture data (a test for each file of test/fixtures/importers/expected) and
  from sources in Mac Roman and code page 437 (test/fixtures/importers/encodings, where they are kept
  as UTF-8; test/encode_fixtures.py writes them in their encoding when the tests run), what import_datasets
  refuses, the order it writes and lists in, and import_round_trips, which loads and saves each dataset
  back byte for byte, in its text and through a header, and finds each dataset's synonyms and antonyms
  among its words. import_full and import_full_round_trips (full_data) do the same over all of
  data_reader/data. Each folder of datasets is emptied before it is written
- mini_q_library compares a dump of the library a mini build with `--bake=q` installs with
  test/fixtures/reader/expected/mini_library_q, as mini_library does for the mini build
- build_and_install.py builds import_datasets beside the data reader and runs it before the
  reader: each source is written as a dataset into `datasets` of the workspace, from the data as the
  reader's build unpacked it, and a source the importers refuse stops the build. mini_datasets and
  mini_q_datasets find in a mini build and in one with `--bake=q` the datasets of
  test/fixtures/importers/expected
- dataset::Contributions::load() reads a dataset back: its words in the file's order, each synonym and
  antonym as the position of a word of the same dataset, and its attributes. It refuses a file that is
  no dataset and says why: one that doesn't load as one `contributions` matchable with strings for names
  and a dataset's properties (a word on two lines is a syntax error there; a syntax error comes with
  MatchableMaker's reason, as a base's does, such as `line 17: the variant about, which the matchable
  already has`), one whose `dataset` attribute isn't its file's name, and one with a spelling that
  can't be a word, a part of speech or a flag that is no 0 or 1, or links that are no list or name a
  word the dataset doesn't declare.
  importers_rules checks each refusal, and that the words of every rule come back from the dataset they
  are saved as; import_round_trips and
  import_full_round_trips load each dataset and save it back byte for byte
- dataset::Collection::load() reads a dataset's file as it is written by hand: a dataset of its own, or
  a fork, whose `parent` attribute names its parent dataset and the SHA-256 of the parent's baked file
  (`attribute parent moby-word-compound <64 lower-case hex digits>`), and which holds a `contributions`
  and a `corrections` matchable of the same properties. A correction with no values removes its word, a
  `1` removes that part of speech or flag, and a link removes that link both ways. It refuses, beside
  what a dataset can't hold: a `parent` attribute that is not a name and a SHA-256, a fork that names
  itself, corrections without a parent, a fork without both matchables, and a correction that removes
  nothing on its own line (`is_name=0`, a `pos` without a 1) or lists a link from one of its words only.
  A refusal in the corrections starts with `corrections, `. importers_rules checks each refusal
- dataset::bake() gives a fork's data: the parent's words in the parent's order less the words the fork's
  corrections remove, then the words its contributions add; of each word, its parts of speech, flags and
  links less what the corrections remove, then what the contributions add. It refuses a correction that
  removes nothing from the parent (a word, a part of speech or a flag the parent's word lacks, a link the
  parent has neither way) and a value the fork both adds and removes, naming the word. sha256::of() and
  sha256::of_file() give a SHA-256 as `sha256sum` prints it, which names a fork's parent.
  bake_rules checks what a fork bakes into and each refusal, and the SHA-256 of known texts, of texts
  around the end of a block, and of a file
- bake_datasets, built and installed beside import_datasets: it bakes each dataset written by hand, a
  file of the data directory, into the datasets directory, a fork after its parent. It refuses, naming
  the file: a name an importer writes, a file that is neither a dataset nor a fork, a parent that is no
  dataset, a parent whose baked file has another SHA-256 than the fork names (it gives both), a line of
  parents that comes back to a fork, and what dataset::bake() refuses. data_reader installs every file
  of data_reader/data, so a new fork needs no line in its CMakeLists.txt. bake_fixture bakes the
  fixture data's `shtroizel` into the folder import_fixture fills, and bake_shtroizel finds it as
  test/fixtures/importers/expected holds it; bake_refuses tests for each refusal, bake_order for a fork
  of a fork baked after its parent (test/fixtures/bake), bake_usage, and bake_full over all of
  data_reader/data
- bake_datasets takes the basespec a build is for, and build_and_install.py passes it. Before it bakes, it
  stops at a basespec that names a dataset beside a fork of it, up the whole line of parents, since the
  dataset would undo the fork's corrections (`'moby-word-acronyms' is listed beside 'a-fork', which
  descends from it`), and at a file that is no basespec it can read. bake_refuses_basespec tests for each, and
  bake_fixture, bake_order and bake_full bake for a basespec
- The first fork, data_reader/data/moby-word-compound-fixed: moby-word-compound less the six entries
  COMPOUND.TXT holds damaged, read in Mac Roman (`P°P`, `P°p`, `ambit pîiousness`, `no one¿nobody`,
  `play dÿ`, `villain dé`). The basespecs all and q name it in place of its parent, and so do the tests'
  basespecs that name what all does. The library is the same byte for byte, since the data reader passes
  over a word with a byte outside 32 to 126. The tests' data holds a copy that names the tests'
  moby-word-compound and corrects nothing, baked as bake_moby-word-compound-fixed expects it, and
  bake_full holds what the bake says of all of data_reader/data: the fork has six words fewer than its
  parent. The README says what a dataset and a fork are
- reader_links test: the data reader's linking and its reflections on the datasets of
  test/fixtures/reader_links/datasets, by the basespec beside them, with a dictionary that is no library. It
  holds which word each word of a dataset means, the wall around the hint words, the order of a term's
  links and the reflections. reader_links_wall_last: a basespec that names the walled dataset last gives the
  same lists
- reader_writes and reader_writes_q tests: data_reader on the fixture data and its datasets, run as a
  build of the base all and as a build of the base q run it. They hold how many tasks it runs and the
  SHA-256 of every file it writes: each leaf header, the leaf list, the book vocabulary and each file
  of the generated arrays, in the text form. The expected listings
  are of what the stage 0 and the stage 1 data reader wrote, and a task's line that doesn't end with
  SUCCESS fails them. reader_defaults: given its two directories, its basespec and its workspace alone, it
  writes what the arguments that state its defaults give. reader_refuses tests:
  it prints its usage for an argument it can't take. reader_stops: it stops at a task that fails and
  runs no task after it. The test suite builds data_reader
- `\` then a key types that key into the search, in the terminal windows and in the window, so the
  keys they take are searchable: `$`, `~`, `` ` `` and `,` in the terminal windows (no comma could be
  typed there before), `!` in the window. `\\` types a backslash
- Switching among the shell, the terminal windows and the window while the program runs: F2 goes to
  the shell, F3 to the terminal windows and F4 to the window, in the terminal windows and in the
  window, each when it can run in this run; `$` goes to the shell from either, and the shell's
  new `:go words` and `:go books` go to the other two. Each comes back as it was left. Closing the window
  quits the program wherever it was opened from, as Esc does in the terminal windows and `:q` in the
  shell
- Settings: the program opens, with no option, the interface that was open when it last ended, when
  that can run now. It keeps it in `settings`, a matchable text file in the folder above its `bin`,
  read and written with MatchableMaker, which the program now builds from the matchable submodule.
  Each setting is a variant of the matchable `Setting` with one `value`; the first, `cur_interface`,
  follows each switch, its value `Shell`, `Words` (the terminal windows) or `Books` (the window): each
  interface is named for what it offers, and where it is drawn is left to what can run. `-s`,
  `--tui-only` and `--shell-only` choose for themselves, and `-c` and the shell reading commands with
  no terminal save nothing
- build_and_install.py hands each `-D<name>=<value>` to the program's CMake as given, so `-Dncurses=OFF`,
  `-Dfltk=OFF` and `-Ddiggable_images=<folder>` build through the script. CMake starts where the script
  was started, so a folder in a `-D` is read from there, and `<root>/build` keeps each one until it is
  given again

### Changed
- The program starts in a root alone. Started from a folder that is no root's `bin`, as its build
  folder, it says that it lies in no root and ends with 1, before it reads an option: `-h` there says
  the same line. It ran there until now, with no settings kept, and `--fill` and `--bake` each said
  the line for themselves (refuses_outside_a_root, fill_no_root)
- `--tests` in the program takes its folder after `=` alone, `--tests=<dir>`: `--tests` with no value
  lists the root's tests, and a folder given as the next argument is an invalid argument. `-j`
  without `--bake` is read with `--test`, and refused with neither
- completable: `:curses`, there since its 1.6.0, is `:go words`, with no alias. `:go` takes the name of an
  interface, `words` or `books`, and with no name, or one it doesn't know, lists those that can open
  in this run; `:books` stays the list of books
- build_and_install.py builds a library in one of three ways, and its usage text leads with them: with
  `--bake=<base>` alone from nothing, removing the base's build directory first; with `-r`
  incrementally, compiling what is out of date; with `-f` incrementally and reading the data again. A
  library needs `--bake=<base>`: build_and_install.py without it, which built the whole dictionary,
  builds the program alone, says where it is and names the basespecs that come with matchmaker, and `-r`
  or `-f` without it stops the script. `-r` is `--incremental` (was `--retain`) and `-f` is
  `--fresh-data` (was `--force_stage_1`). `-f` implies `-r`: `-f` alone, which built from nothing,
  goes on with the build directory
- build_and_install.py reads the options of its own, which are `--root`, `-S`, `-j`, `-d`, `-s` and
  `-D`, and hands every other argument to the program it builds, which builds the library. It names
  the arguments it hands over, on one line a shell can read back, before it makes the toolchain whole,
  and it looks for the basespec of `--bake` first (handover tests). Without `--bake` it builds the program
  alone and starts none, so it stops at an argument it doesn't read itself, a mistyped `--bak=q` or
  `--fill=<folder>`, with one line and the exit status 2 before it builds anything (unread tests).
  Without `-s` it hands the tests of
  its tree to the program as `--tests`. The program refuses an argument it
  doesn't have with `invalid argument: <argument>` and the exit status 1, where the script printed
  getopt's line and its usage. Each option is an argument of its own, for the script and for the
  program: `-r -e`, where `-re` also worked. The script stops at an argument of one hyphen and several
  letters, `-re` or `-Sd`, with one line and the exit status 2 before it builds anything, and a letter
  of the script's keeps its value at once or as the next argument, `-j14` or `-j 14` (own_argument
  tests). The tests of a bake's options run the program
- The data reader's build finds the archives of the data's folder, where its CMake file listed five by
  name. mini_q builds from the fixture data packed as `data_reader/data` is (mini_q_data)
- A bake builds matchable into its build directory, in `matchable_install`, where the data reader and
  the libraries find it whichever slot the run installs into, and the slot takes matchable's headers and
  libraries from there. A bake from nothing builds matchable's tests with it, from the source the program
  carries, installs them beside it (`matchable_install/share/matchable/test`) and runs them there, each
  a second time quietly, before it builds the data reader, which it now says. A test that fails is named
  and stops the bake, which then bakes nothing. So each base's matchable is tested by the compiler and
  the C++ library that build the base. A slot holds none of the tests (matchable_tests tests,
  mini_folders)
- The basespecs of the tree lie in `data_reader/data/basespecs`, where a fill finds them with the data
  (`data_reader/bases` before)
- Every build installs under the same names, `lib/matchmaker` and `include/matchmaker`, whatever its
  basespec: a build with `-q` installed as `matchmaker_q`. A base lies in its root under its basespec's name,
  and a program picks its matchmaker by path
- `-r` and `-f` stop, before anything is built, at a build directory that keeps no basespec, one made before
  a build kept its basespec or one that isn't there, and say to build from nothing. `-r` on a build
  directory that wasn't there built from nothing
- The data reader reads what a basespec names, where its tasks named each source and its arguments chose
  which of them add words. It has one task, `reading`, that runs for each dataset the basespec names
  (`reading moby-word-single`), and one, `linking`, for each dataset with links; a book's tasks run where
  the basespec names the book. The entries that add words are read first, in listed order, then the ones
  that only annotate. A dataset is loaded once. Every walled dataset's words stand behind the wall before
  any link is added, so a basespec may name a walled dataset anywhere. Each library is as it was
- The line of each of the data reader's tasks ends with SUCCESS when the task ends well, however little
  it had to read
- Builds use the pinned toolchain for matchable, the data reader and the libraries unless `-S` is given,
  building it first when it isn't there yet. libc++, libc++abi and libunwind are linked into each library, so an
  install loads into programs built with any compiler. Libraries link with lld unless `--linker` names
  another. Toolchain builds need cmake 3.21 or newer and ninja. The tests keep the system compiler, and
  mini_export_units builds its units with the toolchain
- Running the data reader again (`-r -f`) compiles only the generated files whose content changed:
  files it writes with the same content keep their earlier modification times
- The ordinal summations are generated arrays: the data reader writes the terms of each summation, from
  0 up to the largest a term has, in blocks, as it writes each term's links, in place of
  ordinal_summation.h, a header of 21,777 vectors that matchmaker.cpp compiled and that each program
  built on the heap as the library loaded. Nothing is allocated for them, a word added or taken out with
  `-f` no longer compiles matchmaker.cpp again, and a term whose summation is over 21,776 is listed with
  the others
- `--time-compiles=<file>` works with `-r`: a kept build logs to the file given, and changing the
  file no longer compiles everything again
- Requires matchable 16.0.0 (unreleased: matchable's dev branch at f41eed1), which compares
  names as unsigned bytes, lets each leaf declare its sort key, lets matchmaker search a leaf's names
  with its own comparison, finds a MatchableMaker variant by name in constant time, refuses a file
  that declares a variant its matchable already has, destroys a type's storage with the code that
  built it under MATCHABLE_DESTROY_STATICS, allocates nothing for grab() or a copy of a variant,
  compiles a property of type bool and builds and passes its tests with libc++
- A closed library gives back what it allocated: the libraries are compiled with
  MATCHABLE_DESTROY_STATICS, so their words, names and values go when the program closes the library,
  and a program that opens and closes it again and again keeps the same memory. What a call gave goes
  with the library. A build with `-e` keeps them for the units of words that grow its leaves
- The calls read the leaves and the generated arrays through one view, set when the library is
  compiled. The data reader writes each leaf's first index as one more generated array, `leaf_firsts`,
  in place of the table of the leaves' first indexes that the library built on the heap at its first
  call, so no call allocates for it. mini_close and mini_system_close check that the first call after
  each open, mm_count(), allocates nothing
- mm_lookup(), mm_lookup_any_case() and mm_complete() search the leaves' first words and then one leaf's
  names, comparing words where they are: none of them allocates, and mm_complete() takes O(log N) string
  comparisons however many terms match. Each leaf gives its names table (mm_names_<leaf>) instead of a
  lookup function
- Words sort in matchmaker's own order instead of matchable's: by the word with its ASCII letters
  lowercased, then by the word itself, so a word's case forms sit together, capitals first (Apple, apple,
  apply). Symbols and digits no longer all sort before letters. Every leaf declares the order with
  MATCHABLE_SORTKEY, and the leaf type headers installed with `-e` carry it too. Alphabetic indexes
  differ from earlier builds
- mm_complete() ignores case: "ab" and "AB" both complete to Abbey, abbey and ABBA. Its signature is
  unchanged. mm_lookup() still matches case exactly
- A word of a thesaurus means its exact spelling when the dictionary has it, otherwise its only case
  form, otherwise it is skipped. 51155, a scanned book with stray capitals, is taken in lower case
  first, so a proper noun with no lower case form, such as Croesus, keeps its synonyms
- Leaves are ranges of the sorted words instead of prefix tree nodes. The data reader cuts the words
  by content: a leaf ends before a word whose hash is 0 mod 60 once it holds 20 words, and always at the
  budget, so the same words always give the same leaves and an added word usually changes only its own
  leaf. Leaves are named by up to 4 bytes of their first word and 12 hex digits of its hash, and lookups
  binary search the leaves' first words. Term indexes and mm_* answers are unchanged
- The leaves go into 4 libraries instead of 16 (`LEAFLIB_COUNT`); each holds about a quarter of a
  complete build
- Every library links with gold where it is available (except on sparc64), the leaf libraries too; gold is
  no longer passed on to programs that link matchmaker
- build_and_install.py builds with Ninja when it is installed, and Ninja links only as many leaf libraries
  at once as fit in half of the machine's memory, estimated from the size of each library's generated
  headers. A build directory keeps the generator it was made with. The estimate follows the linker: lld
  and mold need less memory than gold
- The longest order, book locations, book text and which books use each term are plain arrays of int:
  the data reader writes them into the workspace (`generated_src/arrays`) and libmatchmaker compiles
  them in, in binary form by default (`--array-form`). The leaves no longer hold a longest-order index,
  book locations or book flags, so moved book text compiles no leaf, and books are no longer C++
  generated from templates. The large arrays are compiled in several files (`--array-budget`), and a
  lookup finds its file with a shift. mm_as_longest(), mm_locations() and mm_is_used_in_book() are O(1).
  The mm_* answers are unchanged
- Each term's synonyms, antonyms and embedded terms are generated arrays of int as well.
  The data reader writes each kind in blocks of a power of two of terms, cut within `--array-budget`
  like locations, and libmatchmaker compiles them in. A leaf holds its own words and what is known of
  each alone, so a word added to the dictionary, which moves the index of every term after it, changes
  the header of the leaf it joins and the arrays. mm_synonyms(), mm_antonyms() and mm_embedded() are
  O(1) where they searched for the term's leaf. The mm_* answers are unchanged
- A build is one stage in one build directory, where it was two stages in two. build_and_install.py
  builds matchable once, runs the data reader into the one workspace, `workspace` in the build
  directory (the datasets, the leaves and the generated arrays), and compiles and links every library
  from it: each
  leaf and each source of libmatchmaker is compiled once, and no stage 0 library is built for a reader
  to ask. `<build_dir>_stage_0` is gone, and the tests, the data reader and matchable build in folders
  of the build directory. The install holds what it held. scripts/generate_code.py keeps the folders
  among the leaves' sources, where the reader's arrays are
- The data reader finds embedded terms by looking up the pieces that end where a piece may end, in
  place of a scan back through the dictionary from each term, an mm_at call per term passed. A term with
  no separator is never looked up
- The data reader takes its words from the datasets import_datasets writes, where the stage 0 reader
  read the sources itself: each word with its parts of speech and flags, passing over a word with a byte
  outside printable ASCII, in the order and the dictionary modes the sources were read in, so every leaf
  header is as it was. A dataset that doesn't load stops it with the reason. It still reads the books
  from the data
- The two words the reader added by hand while saving are the dataset `shtroizel`, written by
  hand and kept beside the sources as data_reader/data/shtroizel; a fill brings it into a root. Each
  basespec of data_reader/data/basespecs names it, so every library has its words, as before
- The data reader reads the datasets directory alone: build_and_install.py runs bake_datasets after
  import_datasets, which bakes `shtroizel` there as it is, and a name in both folders is the bake's
  refusal (bake_refuses_imported_name, in place of basespec_refuses_two_directories). basespec::load() and
  basespec_check take the datasets directory alone. Every library is as it was. full_data_unpack copies each
  dataset written by hand
- The task `reading Keys` of the stage 0 reader is `reading crumbs-hints` and
  `reading crumbs-hint-definitions`
- The reader_words tests read the datasets of test/fixtures/importers/expected, and reader_full those
  that import_full writes; reader_words_shtroizel finds the words of the dataset written by hand, and
  reader_refuses_dataset that a dataset which doesn't load stops the reader
- A file matchmaker names has no .txt, the test fixtures and the working files of the tests among
  them. A file a third party named keeps its name
- The data reader keeps its words in one table, each with its parts of speech and its flags, where
  the stage 0 reader sorted them into a bucket for each parent prefix while it read. Every leaf header
  is as it was. The task `preparing prefixes` is gone, with the parent prefix file
- The expected files of the reader_words tests list each word without its bucket
- The Crumbs keys are the Crumbs hints. The file is someone's notes on the book's terms, helpful and no
  authority, and "key" stays the name of a word's sort key. It is `hints/hints` in
  data_reader/data/Crumbs/Crumbs.tar.gz, where it was `keys/keys`, and data of your own holds it under
  the same name. Its datasets are `crumbs-hints` (`Crumbs Hints`) and `crumbs-hint-definitions`
  (`Crumbs Hint Definitions`), written by import_crumbs_hints. No library changes
- The data reader takes its links from the datasets import_datasets writes, where the stage 1 reader
  read the hints, 51155 and 3202 itself. It adds each dataset's links word by word: a word means its
  exact spelling when the dictionary has it, otherwise its only case form, and the hint words take links
  from `crumbs-hints` alone, as before. A term's synonyms and antonyms keep their order, and the
  generated arrays of a build with every dictionary are as they were. The stage 1 reader's tasks
  `reading Keys`, `reading 51155` and `reading 3202` are `linking crumbs-hints`, `linking fallows` and
  `linking moby-thesaurus`. A dataset that doesn't load stops the reader with the reason
- One data reader, `data_reader`, does the work of the stage 0 and the stage 1 data reader, which are its
  tasks up to `saving matchables` and its tasks after it. It reads the datasets and the books for their
  words and saves the leaf headers, and then, with every word known, takes the links, reads the books' text
  and writes the generated arrays. The tasks after saving take each term's alphabetic index from the
  reader's word table (data_reader/src/terms.h), where the stage 1 reader asked a stage 0 library that had
  to be compiled first: the reader needs no library, and a build of another base no reader of its own. Its
  arguments are the data directory, the datasets directory, the basespec and the workspace, and then, each
  optional, the thread count, the leaf budget, the array budget and the array form. It reads the basespec
  first and stops at a file that is no basespec. A run empties the folders of the leaf headers, the book
  vocabulary and the arrays before it writes them. It builds from data_reader/CMakeLists.txt with
  data_reader/scripts/build_and_install.py; the projects and build scripts of data_reader/stage_0 and
  data_reader/stage_1 are gone, and their sources are in data_reader/src, with the header the library shares
  with the reader in data_reader/include. Every leaf header and every generated array is as the two readers
  wrote it
- `-f` runs the importers and the data reader again, the reader built first from what changed in its
  sources, so the datasets are imported and the leaves written again too, and the workspace is written
  anew. A file the workspace gets with what it held keeps its time: the same data compiles nothing
  again, and moved book text only the arrays that hold it, as before
- A run that writes the workspace anew keeps the earlier one beside it (`workspace_before`)
  until the new one is whole, and the next run puts it back when it finds it. So a run that is stopped,
  or whose data reader fails, leaves the workspace as it was: `-r` goes on from it and compiles
  nothing again, and `-r -f` compiles only what changed. A build that starts fresh and is stopped
  while its data reader runs has no workspace yet, so `-r` runs the reader for it
- The tests of the data reader have the one label `reader` and names that begin with `reader_`, where the
  labels were `reader0` and `reader1`: `reader_words_<name>` for the words the reader keeps
  (`reader0_<name>`), `reader_links` for the `reader1` test of that name, and the others without the digit.
  They read a basespec where they named tasks and a dictionary mode: the basespecs of
  data_reader/data/basespecs, and basespecs of test/fixtures/reader/basespecs that name one source. Their
  fixtures are test/fixtures/reader and test/fixtures/reader_links, and `UPDATE_EXPECTED=1 ctest -R reader_`
  rewrites the expected files
- completable: built against a matchmaker that builds a base from a basespec, the file that names the
  datasets and the books a library is built from (`--bake=<base>`), and that installs every library
  under the same names
- diggable: the pictures of the Crumbs book lie outside this repository, in matchmaker-datasets under
  `crumbs/images/`. `-Ddiggable_images=<folder>` installs the files of that folder as diggable's
  pictures, and without it diggable is built and installed with no picture
- matchmaker, completable, and diggable are one repository. The library lies in `matchmaker/`,
  completable in `program/shell/`, `program/tui/`, `program/scripts/`, and `program/test/`,
  diggable's window in `program/gui/`, the code both share in `program/common/`, and matchable is a
  submodule at the top. Every script and CMake file is reached by its folder from the top, as in
  `matchmaker/scripts/build_and_install.py`. The library and completable build and install what they
  did
- completable and diggable open their matchmaker library at run time, always, and build with no
  matchmaker installed. `-l` opens one at start: completable then starts at its completion
  tab, and without it at its matchmaker tab, where a library is chosen. diggable takes `-l` beside
  FLTK's own options. The tests that need a library open the base `-Dtest_base` names
- completable and diggable are built by one CMake project, `program/CMakeLists.txt`, at C++20 (diggable
  was C++17) and the repository's version, with the shell, the terminal windows and the window as
  three libraries. `-Dncurses=OFF` leaves out the terminal windows and `-Dfltk=OFF` the window, in
  any mix, and a configure with one of them on stops when its library isn't found. The tests of both
  run from the one build directory
- The terminal windows show the filter with F5 alone, where every F key showed it; F2, F3 and F4
  switch among the interfaces
- The terminal windows' first tab is `completion`, named for what it does, where it showed
  `completable`; its letter in the tab indicator stays `c`
- The program is one executable, `matchmaker`, built from the shell, the terminal windows and the
  window. With no option it starts the window when a display answers, else the terminal windows when a
  terminal is attached, else the shell, reading commands from stdin. `--tui-only` starts the terminal
  windows, and stops at its start with a line that says why when there is no terminal or the build has
  none. `--shell-only` starts the shell alone, where `:go words` says words is not in this run. `-s`,
  `-c`, `-n`, `-l` and `borders_disabled` are completable's, and the window takes FLTK's own options
  beside them
- diggable: without `-l` it starts with no library, where it stopped, and its window shows no book.
  What the window holds of a base (the chapters in each sorting order, the term colors, the term stack,
  the completions, the locations) is built when a library loads and dropped when one unloads. A base
  without a space, a slash, a comma, a minus, a colon, `http` or `]~~` no longer stops it at its
  start. Its first tests run on a virtual display (`Xvfb`): it starts with no library and with
  one, and the window follows a library loaded, unloaded and loaded again
- A release build compiles the leaves at `-O1`, where it compiled them at `-O3`: they compile faster, and
  their calls and size are the same. matchmaker's own code, the leaf table and the arrays stay at
  `-O3`, and a debug build (`-d`) is as it was
- Long options are spelled with hyphens in build_and_install.py, build_toolchain.py,
  data_reader/scripts/build_and_install.py and generate_code.py, each with one spelling.
  build_and_install.py's `--skip-tests` and `--time-compiles` were `--skip_tests` and
  `--time_compiles`, the data reader's script has `--build-dir`, `--install-dir` and `--matchable-dir`
  where the two scripts before it had `--build_dir`, `--install_dir` and `--matchable_dir`, and
  generate_code.py's `--workspace-root` was `--workspace_root`
- build_and_install.py and build_toolchain.py lie in `scripts/` at the top of the repository, where they
  lay in `matchmaker/scripts/`, and are run from there. A build directory made before compiles
  everything once on its next `-r`, since its commands name the library's folder by another path

### Removed
- `-l <library>` in the program, with the path of a library: `-l` takes the name of a base of the root,
  and a path is refused with a line that says where a base lies. A library baked before opens once it
  lies in a root as a base, `<root>/bases/<name>/A/lib/matchmaker/libmatchmaker.so` with the line `A` in
  `<root>/bases/<name>/newest`
- `-Dtest_library=<libmatchmaker.so>` in the program's CMake: `-Dtest_base` names the tests' base by its
  folder. A build folder that kept the option says so once and drops it
- The terminal window "search location", with the folder typed into it and its search for libraries
  under that folder: the window "bases" lists the bases of the root, and a library opens as a base of the
  root
- completable, diggable: the build script of each, last `program/scripts/build_and_install.py`:
  build_and_install.py builds the program into the root. Gone with it are its `-b` and `-i`, its `-c`,
  which named the system's clang, and the `sudo` it installed with into a folder it couldn't write. Its
  `-d` is an option of build_and_install.py
- `-b` (`--build_dir`) and `-i` (`--install_dir`) in build_and_install.py: a base is built and
  installed in its root, in `<root>/bases/<base>`, and `--bake=<base>` names the basespec. A basespec of your
  own lies in `<root>/data/basespecs` under the name `--bake` takes
- The `sudo` a library's install fell back on in a folder it couldn't write: a base is installed into
  its root, which the script stops at when it can't write there
- `--data_dir` in build_and_install.py: a build reads the data of its root, which `--fill=<folder>`
  fills. The data reader's own script has the option, as `--data-dir`
- data_reader/stage_0/scripts/build_and_install.py and data_reader/stage_1/scripts/build_and_install.py:
  the one data reader is built by data_reader/scripts/build_and_install.py, and `-s` (`--stage_0_dir`)
  of the second went with the stage 0 library
- `-q`, `--dictionary` and `--books` in build_and_install.py: a basespec says which datasets add words and
  which books are read. `--bake=q` builds what `-q` built, a copy of `all` with `moby-word-single` and
  `moby-word-compound` marked `annotate_only=1` what `--dictionary=reduced` did, and a basespec of your
  own any other choice. With `-q` go the `_q` it put on the build directory and on the installed
  names (`lib/matchmaker_q`, `include/matchmaker_q`) and the cmake option `q`
- `-a` (`--atomic_libs`) in build_and_install.py, the `_atomic` it put on the build directory and the
  cmake option `ATOMIC_LIBS`: a library for each leaf, which hadn't built since a build took its
  matchable from the install directory
- The data reader's arguments for the dictionary usage and the books
- The README's supported systems list, until builds with the pinned toolchain are tested on them
- `-l` (`--retain_leaves`) in build_and_install.py. It went on with a build without the data reader
  and wrote the leaf table again from the leaf list. `-r` goes on with a build, and writes the leaf
  table again when it is out of date
- `-c` (`--clang`) in build_and_install.py: the pinned toolchain builds every library by default, and
  `-S` with `CC` and `CXX` in the environment picks a system compiler
- mm_definition(). The only definitions were those of 26 Crumbs hints, each a list of terms, and the
  library no longer holds them. The data reader takes no links from the definition lines of the hints
  and still adds their words to the dictionary, so no term's index changes
- scripts/parent_prefixes.txt, which defined the prefix tree and last only sorted the reader's words
  into buckets while it read, and the reader_refuses tests of that file
- The stage 0 mode of the library (`STAGE0` in CMake): a library without the generated arrays, which
  the stage 1 reader asked for each term's index, and the relations_empty test of such a library
- completable: `-q` in its build_and_install.py, with the cmake option `q`: it picked the `matchmaker_q`
  that a matchmaker built with `-q` installed as
- completable: the `:def` shell command and the shell_def_spelling test: matchmaker no longer has
  mm_definition(). completable doesn't ask a library for that function, so it loads libraries with it
  and without it
- The executables `completable` and `diggable`: `matchmaker --tui-only` is what completable was, and
  `matchmaker` with a display what diggable was
- completable and diggable linked to a matchmaker: the cmake options `matchmaker_DL` and
  `matchmaker_DIR`, and `-m` (`--matchmaker_dir`) and `-l` (`--dynamic_loading`) in completable's
  build_and_install.py

### Fixed
- The data reader read one element before the start of its longest order while finding the terms of
  each length
- A 51155 key that means a hint word gives no links. Its synonyms and antonyms went to the key of the
  entry before it. No key did that in a build with every dictionary. In a `-q` build two did, through
  their only case form: `anon` had the lists of Anonymous and `rooted` those of Rot, 18 links with their
  reflections, which a library of the base q no longer holds
- mm_is_used_in_book() is true for every word of a book's text and every phrase around one. It answered
  from the book's vocabulary alone, so a term could have locations in a book that didn't use
  it: a word inside a longer token, such as bark in "4bark", or a dictionary phrase such as ice cream. The
  vocabulary's marks stay, so no term loses one. The fixture has a post with both, and the locations
  check of mini_library_check expects a book to use each phrase around its words
- mm_embedded() no longer cuts inside a word: an embedded term that starts with a separator, such as the
  suffix entry -s, ends at a separator or before one. jig-saw was [jig, -s, aw] and is [jig, -, saw], and
  terms whose split failed on such a piece, such as half-starved, have their lists. Book text expands
  phrases by these lists
- The tests build with GCC 12 and newer. mini_library_check counts allocations through an operator
  new and delete of its own, and GCC stopped at them (mismatched-new-delete) where it inlined one.
  They are kept out of line now
- The full_data tests unpack a changed archive into an emptied folder (test/extract_data.cmake), so
  the folder holds what its archives hold now. A member an archive no longer had stayed before, and the
  tests passed on it. full_data_unpack_rules runs the script on made-up archives
- The program compiles with libc++, and so with the pinned toolchain. Two names were spelled as libstdc++
  keeps them inside itself (`std::filesystem::__cxx11::filesystem_error` and
  `std::chrono::_V2::system_clock`), and the terminal windows kept a `std::stack` of a type they only
  declared. Its link lines no longer name `stdc++fs`, a library of GCC that a C++20 build doesn't need
- The window takes the time since a resize began from `steady_clock`. Built with libstdc++ it read the
  system's clock, so a resize after the time was set back went to the chapter the resize before it had
  started from

## [4.1.0] - 2026-11-19

### Added
- `--dictionary=<all|reduced|none>` in build_and_install.py chooses which dictionary sources add words,
  replacing the q usage modes. `-q` is still short for `--dictionary=none --books=Crumbs`
- `--books=<books>` chooses which books are included, independently of the dictionary sources
- `--data_dir=<dir>` builds from other data with the same layout as data_reader/data
- `--time_compiles=<file>` logs each compile's time and peak memory (Linux and macOS)
- `-s` (`--skip_tests`) skips the tests build_and_install.py now runs before the stage 0 data reader
- A ctest suite in test/: generator and routing checks, data reader fixtures for each source, a stage 0
  run over the full data, and a mini build of a whole library from fixture data
- CHANGELOG.md

### Changed
- Requires matchable 15.0.0
- Prefixes cover every printable symbol explicitly, so symbols sort the way matchable compares strings.
  Term indexes for symbols differ from 4.0.0 libraries
- The prefix tree is defined once, in scripts/parent_prefixes.txt, and walked with generated byte tables
  instead of parent matchables
- Only the leaves that hold words are generated and compiled, which removes most leaf compiles
- The libraries export only the mm_* API, so the loader resolves far fewer relocations at startup
- mm_complete finds the end of a completion by search instead of visiting every match
- Leaf terms are read by reference instead of through a copied matchable handle
- Parts of speech are merged across sources in stage 0, so words keep the flags from 3203
- Annotate-only sources run after the sources that add words, so their marks are kept
- Sub-builds of matchable and the data readers live under the -b build directories, and -j reaches every
  step
- matchmaker.h states the real complexities (O(log N) for functions taking an index) and documents that
  mm_complete's start is where the prefix would be, possibly mm_count(), when nothing matches. The
  mm_definition parameter `embedded` is named `definition`

### Fixed
- mm_from_ordinal_summation and mm_parts_of_speech return empty results for out-of-range arguments
- The stage 0 reader keeps the last word of each 3201 file
- The stage 0 reader adds the Crumbs title and author, and the names the saving adds, in every mode
- Both data readers convert Crumbs post hours to 24-hour time the same way: 00 to 23, zero padded
- The stage 1 reader reads each thesaurus line whole, so no word becomes a key with the rest of a line as
  its synonyms
- The stage 0 reader refuses parent prefixes deeper than 5 and no longer divides by zero in progress for
  small inputs, and neither does the stage 1 reader
- Long options in the build scripts take their values (`--build_dir=x`, `--jobs=4`), and the leftover
  `-m` option is refused
