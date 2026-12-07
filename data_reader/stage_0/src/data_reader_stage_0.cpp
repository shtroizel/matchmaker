#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <queue>
#include <vector>

#include <matchable/matchable.h>
#include <matchable/matchable_fwd.h>
#include <matchable/MatchableMaker.h>

#include <matchmaker/parts_of_speech.h>
#include <matchmaker/data_reader_common.h>

#include <SerialTask.h>
#include <Stage0Data.h>
#include <prepare_prefixes.h>
#include <read_crumbs.h>
#include <read_datasets.h>
#include <save_matchables.h>

#include <cstdlib>



void print_usage();



int main(int argc, char ** argv)
{
    if (argc < 7 || argc > 10)
    {
        std::cout << "invalid usage!" << std::endl;
        return 2;
    }

    Stage0Data::data_dir() = argv[1];
    Stage0Data::datasets_dir() = argv[2];
    Stage0Data::book_vocab_dir() = argv[3];
    Stage0Data::output_dir() = argv[4];
    Stage0Data::parents_filename() = argv[5];
    Stage0Data::leaves_filename() = argv[6];

    Stage0Data::dictionary_mode() = dictionary_usage::all::grab();
    if (argc >= 8)
    {
        Stage0Data::dictionary_mode() = dictionary_usage::from_string(argv[7]);
        if (Stage0Data::dictionary_mode().is_nil())
        {
            print_usage();
            return 2;
        }
    }
    std::cout << "dictionary usage: " << Stage0Data::dictionary_mode() << std::endl;

    if (!select_books(argc >= 9 ? argv[8] : "all"))
    {
        print_usage();
        return 2;
    }
    if (argc == 10)
    {
        Stage0Data::leaf_budget() = std::atoi(argv[9]);
        if (Stage0Data::leaf_budget() < 1)
        {
            print_usage();
            return 2;
        }
    }
    std::cout << "leaf budget: " << Stage0Data::leaf_budget() << std::endl;

    std::cout << "books:";
    for (auto const & book : selected_books().currently_set())
        std::cout << " " << book;
    std::cout << std::endl;


    std::vector<SerialTask::Type> tasks{SerialTask::preparing_spc_prefixes::grab()};
    for (auto const & task : Stage0Data::reading_order())
        tasks.push_back(task);
    tasks.push_back(SerialTask::saving_spc_matchables::grab());

    SerialTask::reset_progress();
    int const magic_number = 58;
    // std::cout << "         1         2         3         4         5         6         7         8\n"
    //           << "12345678901234567890123456789012345678901234567890123456789012345678901234567890"
    //           << std::endl;
    for (SerialTask::Type task : tasks)
    {
        std::cout << "       ------> " << task << std::flush;
        task.set_progress_steps(magic_number - task.as_string().length());
        if (nullptr == task.as_run())
        {
            std::cout << "\nrun function is null!" << std::endl;
            abort();
        }

        task.as_run()(task);

        for (int i = task.as_printed_progress(); i < task.as_progress_steps(); ++i)
            ++task.as_mutable_progress();
        SerialTask::check_progress(task);
        std::cout << std::endl;
    }

    return 0;
}



void print_usage()
{
    std::cout << "program expects 6 to 9 arguments:\n"
              << "    [1]  data directory: the books and the dataset written by hand\n"
              << "    [2]  datasets directory: the datasets import_datasets wrote from the data directory\n"
              << "    [3]  book vocabulary directory\n"
              << "    [4]  output directory\n"
              << "    [5]  parent prefix filename (scripts/parent_prefixes): buckets while reading\n"
              << "    [6]  leaf list filename (written: each leaf's name and first word)\n"
              << "    [7]  dictionary usage (optional, defaults to all), one of:";
    for (auto v : dictionary_usage::variants_by_string())
        std::cout << " " << v;
    std::cout << "\n    [8]  books (optional, defaults to all), all or a comma separated list of:";
    for (auto v : Buch::variants_by_index())
        std::cout << " " << v;
    std::cout << "\n    [9]  leaf budget (optional, defaults to 170), the most words in a leaf";
    std::cout << std::endl;
}
