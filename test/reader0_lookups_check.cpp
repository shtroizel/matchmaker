// reader0_lookups_check <data dir> <datasets dir> <work dir>
// Fills the stage 0 reader's word table as a build with every dictionary and every book does: each reading
// task in the reader's order, then saving, which adds the words of the dataset written by hand. Runs the
// checks of lookup_checks.h on the table, which mini_library_check runs on a library, after the reading
// tasks and again after saving, when words were added after lookups, and then through the functions of
// terms.h, which the tasks after saving call. Prints the count and each word in index order, as
// "<count> terms" and a "[<word>]" line each, for expect_terms.py to compare with the terms of the mini
// library's dump.
#include <climits>
#include <filesystem>
#include <iostream>
#include <string>

#include <matchmaker/data_reader_common.h>

#include <SerialTask.h>
#include <Stage0Data.h>
#include <terms.h>

#include "lookup_checks.h"
#include "reader0_table.h"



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
        task.set_progress_steps(magic_number - task.as_string().length());
        task.as_run()(task);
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
        Stage0Data::WordTable const & table = Stage0Data::words();
        for (int i = 0; i < table.count(); ++i)
        {
            std::string const & spelling = table.at(i).spelling;
            int length{-1};
            if (mm_at(i, &length) != spelling || length != (int) spelling.size())
                problem("mm_at(" + std::to_string(i) + ") is not " + spelling + " with its length");
            if (mm_ordinal_summation(i) != Stage0Data::ordinal_summation(spelling))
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
    if (argc != 4)
    {
        std::cerr << "usage: " << argv[0] << " <data dir> <datasets dir> <work dir>" << std::endl;
        return 2;
    }

    std::filesystem::path const work{argv[3]};
    std::filesystem::remove_all(work);
    std::filesystem::create_directories(work / "book_vocabulary");
    std::filesystem::create_directories(work / "out");
    Stage0Data::data_dir() = argv[1];
    Stage0Data::datasets_dir() = argv[2];
    Stage0Data::book_vocab_dir() = (work / "book_vocabulary").string();
    Stage0Data::output_dir() = (work / "out").string();
    Stage0Data::leaves_filename() = (work / "leaf_list").string();
    Stage0Data::dictionary_mode() = dictionary_usage::all::grab();
    select_books("all");

    // the reader's progress output goes to stderr, leaving stdout for the result
    auto * const out = std::cout.rdbuf(std::cerr.rdbuf());
    SerialTask::reset_progress();
    for (auto const & task : Stage0Data::reading_order())
        run(task);
    check("after reading", table_lookups());

    int const read = Stage0Data::words().count();
    run(SerialTask::saving_spc_matchables::grab());
    if (Stage0Data::words().count() == read)
        problem("saving added no word, so no lookup follows a word added after a lookup");
    check("after saving", table_lookups());
    check("through terms.h", terms_lookups());
    check_terms();
    std::cout.rdbuf(out);

    std::cout << Stage0Data::words().count() << " terms\n";
    for (int i = 0; i < Stage0Data::words().count(); ++i)
        std::cout << "[" << Stage0Data::words().at(i).spelling << "]\n";
    return problems == 0 ? 0 : 1;
}
