#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <thread>

#ifdef Q_ONLY
    #include <matchmaker_q/matchmaker.h>
#else
    #include <matchmaker/matchmaker.h>
#endif

#include "array_cuts.h"
#include "Stage1Data.h"
#include "SerialTask.h"
#include "write_array.h"





void print_usage();



int main(int argc, char ** argv)
{
    if (argc < 4 || argc > 8)
    {
        print_usage();
        return 2;
    }

    std::cout << "******* stage 1 data reader *******\n" << std::endl;

    Stage1Data::nil.as_mutable_data_dir() = argv[1];
    Stage1Data::nil.as_mutable_datasets_dir() = argv[2];
    Stage1Data::nil.as_mutable_workspace_dir() = argv[3];
    int thread_count = argc >= 5 ? std::atoi(argv[4]) : (int) std::thread::hardware_concurrency();
    if (thread_count < 1)
        thread_count = 1;
    Stage1Data::nil.as_mutable_thread_count() = thread_count;

    if (!select_books(argc >= 6 ? argv[5] : "all"))
    {
        print_usage();
        return 2;
    }
    std::cout << "books:";
    for (auto const & book : selected_books().currently_set())
        std::cout << " " << book;
    std::cout << "\n" << std::endl;

    int const array_budget = argc >= 7 ? std::atoi(argv[6]) : 1000000;
    if (array_budget < 1)
    {
        print_usage();
        return 2;
    }
    Stage1Data::nil.as_mutable_array_budget() = array_budget;

    array_files::Form array_form{array_files::Form::binary};
    if (argc == 8 && !array_files::parse_form(argv[7], array_form))
    {
        print_usage();
        return 2;
    }
    Stage1Data::nil.as_mutable_array_form() = array_form;

    // every task writes its arrays anew, so no unit of an earlier cut or form stays behind
    std::filesystem::remove_all(arrays_dir());
    if (!array_files::write_form(arrays_dir(), array_form) ||
            !write_value("unit_shift", array_cuts::unit_shift(array_budget)))
        return 1;

    Stage1Data::nil.as_mutable_by_longest().reserve(mm_count());
    Stage1Data::nil.as_mutable_embedded_words().reserve(mm_count());
    for (int i = 0; i < mm_count(); ++i)
        Stage1Data::nil.as_mutable_embedded_words().push_back(std::vector<int>());
    Stage1Data::nil.as_mutable_synonyms().resize(mm_count());
    Stage1Data::nil.as_mutable_antonyms().resize(mm_count());
    Stage1Data::nil.as_mutable_walled().resize(mm_count());

    SerialTask::Flags tasks;
    for (auto const & task : SerialTask::variants_by_index())
        if (SerialTask::book_of(task).is_nil() || selected_books().is_set(SerialTask::book_of(task)))
            tasks.set(task);

    SerialTask::reset_progress();
    int const magic_number = 58;
    // std::cout << "         1         2         3         4         5         6         7         8\n"
    //           << "12345678901234567890123456789012345678901234567890123456789012345678901234567890"
    //           << std::endl;
    for (SerialTask::Type task : tasks.currently_set())
    {
        std::cout << "       ------> " << task << std::flush;
        task.set_progress_steps(magic_number - task.as_string().length());
        if (nullptr == task.as_run())
        {
            std::cout << "\nrun function is null!" << std::endl;
            abort();
        }

        if (!task.as_run()(task))
            abort();

        for (int i = task.as_printed_progress(); i < task.as_progress_steps(); ++i)
            ++task.as_mutable_progress();
        SerialTask::check_progress(task);
        std::cout << std::endl;
    }

    return 0;
}



void print_usage()
{
    std::cout << "program expects 3 to 7 arguments:\n"
              << "    [1]  data directory\n"
              << "    [2]  datasets directory, holding the datasets import_datasets wrote\n"
              << "    [3]  stage 1 workspace directory\n"
              << "    [4]  thread count (optional, defaults to the number of hardware threads)\n"
              << "    [5]  books (optional, defaults to all), all or a comma separated list of:";
    for (auto v : Buch::variants_by_index())
        std::cout << " " << v;
    std::cout << "\n    [6]  array budget (optional, defaults to 1000000), the most ints in a compiled file"
              << " of the generated arrays, at least 1"
              << "\n    [7]  array form (optional, defaults to binary), the form the library compiles the"
              << " generated arrays in: binary or text" << std::endl;
}
