#!/usr/bin/env python3
# reader_full.py <reader_fixture> <data dir> <datasets dir> <basespecs dir> <reduced> <work dir>
# Reads the words of the full data and the datasets written from it by each basespec of <basespecs dir> (all, q),
# by the basespec <reduced>, which is all with the word lists SINGLE and COMPOUND marked to annotate, and by
# basespecs written here that name a part of them, checks how the results relate, then prints a summary
# (counts per basespec) for expect_output.py to compare:
# - each basespec saves exactly the words it keeps (reader_fixture checks this)
# - every book vocabulary word is a word, and the vocabulary is the same for every basespec
# - q is the book (its vocabulary and the hints) and the words of shtroizel; reduced adds every
#   dictionary but 3201 SINGLE and COMPOUND; all adds SINGLE and COMPOUND
# - a word kept by more than one basespec has the same parts of speech, ordinal summation and flags

import collections
import os
import subprocess
import sys

fixture, data, datasets, given, reduced, work = sys.argv[1:7]

# the default leaf budget, so the leaf counts are those of a real build
env = dict(os.environ, LEAF_BUDGET='170')

LISTS = ['moby-word-' + n for n in
         ['single', 'compound', 'common', 'names', 'female-names', 'male-names', 'places', 'crosswords',
          'crosswords-delta', 'acronyms']]
DICTIONARIES = LISTS + ['moby-thesaurus', 'moby-part-of-speech']
PARTS = {
    'hints': ['crumbs-hints', 'crumbs-hint-definitions'],
    'shtroizel': ['shtroizel'],
    'reduced_adds': [d for d in DICTIONARIES if d not in LISTS[:2]],
    'all_adds': LISTS[:2],
}
GIVEN = ['q', 'reduced', 'all']

os.makedirs(work, exist_ok=True)
runs = {name: (reduced if name == 'reduced' else os.path.join(given, name), ['save']) for name in GIVEN}
for name, entries in PARTS.items():
    path = os.path.join(work, 'basespec_' + name)
    with open(path, 'w') as f:
        f.write('# matchable text 1\nattribute base ' + name + '\nmatchable basespec\n  names strings\n' +
                '\n'.join(entries) + '\n')
    runs[name] = (path, [])

processes = {}
for name, (basespec_file, save) in runs.items():
    output = os.path.join(work, name)
    with open(output + '.out', 'wb') as out, open(output + '.err', 'wb') as err:
        processes[name] = subprocess.Popen([fixture, data, datasets, basespec_file, output] + save,
                                           env=env, stdout=out, stderr=err)

problems = []
for name, p in processes.items():
    if p.wait() != 0:
        problems.append(name + ': reader_fixture exited with ' + str(p.returncode) + ', see ' +
                        os.path.join(work, name + '.err'))
if problems:
    sys.exit('\n'.join(problems))


def load(name):
    words = {}
    vocabulary = []
    saved = ''
    in_vocabulary = False
    with open(os.path.join(work, name + '.out'), encoding='latin-1') as f:
        for line in f:
            line = line.rstrip('\n')
            if line.startswith('saved '):
                saved = line
            elif line.startswith('vocabulary '):
                in_vocabulary = True
            elif in_vocabulary:
                vocabulary.append(line[5:-1])
            else:
                word_end = line.rfind('] pos=')
                pos, os_, *flags = line[word_end + 2:].split(' ')
                words[line[1:word_end]] = (pos, os_, frozenset(flags))
    return words, vocabulary, saved


results = {name: load(name) for name in runs}
words = {b: set(results[b][0]) for b in GIVEN}


def check(ok, message):
    if not ok:
        problems.append(message)


def sample(s):
    return sorted(s)[:5]


vocabulary = results['all'][1]
for b in GIVEN:
    check(results[b][1] == vocabulary, b + ': vocabulary differs from all')
    missing = set(results[b][1]) - words[b]
    check(not missing, b + ': vocabulary words not kept: ' + str(len(missing)) + ' ' + str(sample(missing)))

expected = {
    'q': set(vocabulary) | set(results['hints'][0]) | set(results['shtroizel'][0]),
}
expected['reduced'] = expected['q'] | set(results['reduced_adds'][0])
expected['all'] = expected['reduced'] | set(results['all_adds'][0])
for b in GIVEN:
    extra = words[b] - expected[b]
    missing = expected[b] - words[b]
    check(not extra and not missing, b + ': ' + str(len(extra)) + ' unexpected words ' +
          str(sample(extra)) + ', ' + str(len(missing)) + ' missing ' + str(sample(missing)))

for a, b in [('q', 'reduced'), ('reduced', 'all')]:
    differ = [w for w in words[a] & words[b] if results[a][0][w] != results[b][0][w]]
    check(not differ, a + ' and ' + b + ': ' + str(len(differ)) + ' words differ ' + str(sample(differ)))

if problems:
    sys.exit('\n'.join(problems))

for b in GIVEN:
    kept = results[b][0]
    flags = collections.Counter(f for (_, _, fs) in kept.values() for f in fs)
    pos = collections.Counter(p for (ps, _, _) in kept.values() for p in ps[len('pos='):])
    print(b + ':')
    print('    ' + results[b][2])
    print('    vocabulary ' + str(len(vocabulary)) + ', words with parts of speech ' +
          str(sum(1 for (ps, _, _) in kept.values() if ps != 'pos=')))
    print('    flags ' + ' '.join(f + '=' + str(n) for f, n in sorted(flags.items())))
    print('    pos ' + ' '.join(p + '=' + str(n) for p, n in sorted(pos.items())))
