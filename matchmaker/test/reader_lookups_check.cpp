// reader_lookups_check <data dir> <datasets dir> <work dir> <basespec> <later basespec>
// Fills the data reader's word table from two basespecs that together name what a build with every
// dictionary and every book reads: the entries of the first in the reader's order, then those of the
// later one, then saving. Runs the checks of lookup_checks.h on the table, which mini_library_check runs
// on a library, after the first basespec and again after the later one, when words were added after
// lookups, and then through the functions of terms.h, which the tasks after saving call. Prints the count
// and each word in index order, as
// "<count> terms" and a "[<word>]" line each, for expect_terms.py to compare with the terms of the mini
// library's dump.
#include <climits>
#include <filesystem>
#include <iostream>
#include <string>

#include <matchmaker/data_reader_common.h>

#include <ArrayData.h>
#include <basespec.h>
#include <SerialTask.h>
#include <WordData.h>
#include <terms.h>

#include "lookup_checks.h"
#include "reader_table.h"



namespace
{
    int problems{0};


    void problem(std::string const & message)
    {
        if (++problems <= 20)
            std::cerr << message << std::endl;
    }


    void run(SerialTask::Type task)
    {
        int const magic_number = 58;
        SerialTask::reset_progress(task);
        task.set_progress_steps(magic_number - (int) SerialTask::label(task).length());
        task.as_run()(task);
    }


    // reads the words of a basespec's entries; false for a file that is no basespec
    bool read(char const * basespec_file, char const * datasets_dir)
    {
        std::string refusal;
        if (!basespec::load(basespec_file, datasets_dir, basespec::name(), basespec::entries(), refusal))
        {
            std::cerr << basespec_file << ": " << refusal << std::endl;
            return false;
        }
        basespec::read(run);
        return true;
    }


    void check(std::string const & when, lookup_checks::Dictionary const & dictionary)
    {
        int const before = problems;
        lookup_checks::terms(dictionary, problem);
        lookup_checks::lookup(dictionary, problem);
        lookup_checks::lookup_any_case(dictionary, problem);
        std::cerr << "checks " << when << ": " << problems - before << " problems" << std::endl;
    }


    // what the functions of terms.h answer beside the lookups: a term's length and its ordinal summation,
    // a lookup that doesn't ask whether the word was found, and the empty answers outside the terms
    void check_terms()
    {
        int const before = problems;
        WordData::WordTable const & table = WordData::words();
        for (int i = 0; i < table.count(); ++i)
        {
            std::string const & spelling = table.at(i).spelling;
            int length{-1};
            if (mm_at(i, &length) != spelling || length != (int) spelling.size())
                problem("mm_at(" + std::to_string(i) + ") is not " + spelling + " with its length");
            if (mm_ordinal_summation(i) != WordData::ordinal_summation(spelling))
                problem("mm_ordinal_summation(" + std::to_string(i) + ") is not that of " + spelling);
            if (mm_lookup(spelling.c_str(), nullptr) != i)
                problem("mm_lookup(\"" + spelling + "\") is not " + std::to_string(i));
        }
        for (int i : {-1, table.count(), INT_MAX, INT_MIN})
        {
            int length{-1};
            if (mm_at(i, &length) != std::string{} || length != 0 || mm_at(i, nullptr) != std::string{})
                problem("mm_at(" + std::to_string(i) + ") is not empty");
            if (mm_ordinal_summation(i) != 0)
                problem("mm_ordinal_summation(" + std::to_string(i) + ") is not 0");
        }
        std::cerr << "checks of terms.h: " << problems - before << " problems" << std::endl;
    }
}



int main(int argc, char ** argv)
{
    if (argc != 6)
    {
        std::cerr << "usage: " << argv[0] << " <data dir> <datasets dir> <work dir> <basespec> <later basespec>"
                  << std::endl;
        return 2;
    }

    std::filesystem::path const work{argv[3]};
    std::filesystem::remove_all(work);
    std::filesystem::create_directories(work / "book_vocabulary");
    std::filesystem::create_directories(work / "out");
    WordData::data_dir() = argv[1];
    WordData::datasets_dir() = argv[2];
    WordData::book_vocab_dir() = (work / "book_vocabulary").string();
    WordData::output_dir() = (work / "out").string();
    WordData::leaves_filename() = (work / "leaf_list").string();
    ArrayData::nil.as_mutable_workspace_dir() = work.string();

    // the reader's progress output goes to stderr, leaving stdout for the result
    auto * const out = std::cout.rdbuf(std::cerr.rdbuf());
    if (!read(argv[4], argv[2]))
        return 1;
    check("after the first basespec", table_lookups());

    int const first = WordData::words().count();
    if (!read(argv[5], argv[2]))
        return 1;
    if (WordData::words().count() == first)
        problem("the later basespec added no word, so no lookup follows a word added after a lookup");
    check("after the later basespec", table_lookups());
    run(SerialTask::saving_spc_matchables::grab());
    check("through terms.h", terms_lookups());
    check_terms();
    std::cout.rdbuf(out);

    std::cout << WordData::words().count() << " terms\n";
    for (int i = 0; i < WordData::words().count(); ++i)
        std::cout << "[" << WordData::words().at(i).spelling << "]\n";
    return problems == 0 ? 0 : 1;
}
