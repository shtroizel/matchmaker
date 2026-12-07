#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include <matchmaker/data_reader_common.h>

#include <array_cuts.h>
#include <SerialTask.h>
#include <Stage0Data.h>
#include <Stage1Data.h>
#include <terms.h>
#include <write_array.h>



namespace
{
    void print_usage()
    {
        std::cout << "program expects 4 to 10 arguments:\n"
                  << "    [1]  data directory: the books and the dataset written by hand\n"
                  << "    [2]  datasets directory: the datasets import_datasets wrote from the data"
                  << " directory\n"
                  << "    [3]  leaves directory: the workspace that gets the leaf headers, the leaf list\n"
                  << "         and the book vocabulary\n"
                  << "    [4]  arrays directory: the workspace that gets the generated arrays and\n"
                  << "         ordinal_summation.h\n"
                  << "    [5]  thread count (optional, defaults to the number of hardware threads)\n"
                  << "    [6]  dictionary usage (optional, defaults to all), one of:";
        for (auto v : dictionary_usage::variants_by_string())
            std::cout << " " << v;
        std::cout << "\n    [7]  books (optional, defaults to all), all or a comma separated list of:";
        for (auto v : Buch::variants_by_index())
            std::cout << " " << v;
        std::cout << "\n    [8]  leaf budget (optional, defaults to 170), the most words in a leaf"
                  << "\n    [9]  array budget (optional, defaults to 1000000), the most ints in a compiled"
                  << " file of the generated arrays, at least 1"
                  << "\n    [10] array form (optional, defaults to binary), the form the library compiles"
                  << " the generated arrays in: binary or text" << std::endl;
    }



    void run(std::vector<SerialTask::Type> const & tasks)
    {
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

            if (!task.as_run()(task))
                abort();

            for (int i = task.as_printed_progress(); i < task.as_progress_steps(); ++i)
                ++task.as_mutable_progress();
            SerialTask::check_progress(task);
            std::cout << std::endl;
        }
    }



    // the tasks declared after saving matchables: those of the selected books and of no book
    std::vector<SerialTask::Type> tasks_after_saving()
    {
        std::vector<SerialTask::Type> tasks;
        bool saved{false};
        for (auto const & task : SerialTask::variants_by_index())
        {
            Buch::Type const book = SerialTask::book_of(task);
            if (saved && (book.is_nil() || selected_books().is_set(book)))
                tasks.push_back(task);
            saved = saved || task == SerialTask::saving_spc_matchables::grab();
        }
        return tasks;
    }
}



int main(int argc, char ** argv)
{
    if (argc < 5 || argc > 11)
    {
        print_usage();
        return 2;
    }

    std::string const leaves_dir{argv[3]};
    std::string const arrays_workspace{argv[4]};
    Stage0Data::data_dir() = argv[1];
    Stage0Data::datasets_dir() = argv[2];
    Stage0Data::book_vocab_dir() = leaves_dir + "/book_vocabulary";
    Stage0Data::output_dir() = leaves_dir + "/generated_include/matchmaker/generated_matchables";
    Stage0Data::leaves_filename() = leaves_dir + "/leaf_list";
    Stage1Data::nil.as_mutable_workspace_dir() = arrays_workspace;

    int thread_count = argc >= 6 ? std::atoi(argv[5]) : (int) std::thread::hardware_concurrency();
    if (thread_count < 1)
        thread_count = 1;
    Stage1Data::nil.as_mutable_thread_count() = thread_count;

    Stage0Data::dictionary_mode() = dictionary_usage::from_string(argc >= 7 ? argv[6] : "all");
    if (Stage0Data::dictionary_mode().is_nil())
    {
        print_usage();
        return 2;
    }
    std::cout << "dictionary usage: " << Stage0Data::dictionary_mode() << std::endl;

    if (!select_books(argc >= 8 ? argv[7] : "all"))
    {
        print_usage();
        return 2;
    }
    if (argc >= 9)
        Stage0Data::leaf_budget() = std::atoi(argv[8]);
    int const array_budget = argc >= 10 ? std::atoi(argv[9]) : 1000000;
    array_files::Form array_form{array_files::Form::binary};
    if (Stage0Data::leaf_budget() < 1 || array_budget < 1 ||
            (argc == 11 && !array_files::parse_form(argv[10], array_form)))
    {
        print_usage();
        return 2;
    }
    Stage1Data::nil.as_mutable_array_budget() = array_budget;
    Stage1Data::nil.as_mutable_array_form() = array_form;
    std::cout << "leaf budget: " << Stage0Data::leaf_budget() << std::endl;

    std::cout << "books:";
    for (auto const & book : selected_books().currently_set())
        std::cout << " " << book;
    std::cout << std::endl;

    // each run writes its leaf headers, its book vocabulary and its arrays anew, so no leaf of other words
    // and no unit of an earlier cut or form stays behind
    for (auto const & written :
            {Stage0Data::output_dir(), Stage0Data::book_vocab_dir(), arrays_dir().string()})
    {
        std::filesystem::remove_all(written);
        std::filesystem::create_directories(written);
    }
    std::filesystem::create_directories(arrays_workspace + "/generated_include/matchmaker");
    if (!array_files::write_form(arrays_dir(), array_form) ||
            !write_value("unit_shift", array_cuts::unit_shift(array_budget)))
        return 1;

    SerialTask::reset_progress();
    run(Stage0Data::reading_order());
    run({SerialTask::saving_spc_matchables::grab()});

    // every word is known from here on, each by its alphabetic index
    Stage1Data::nil.as_mutable_by_longest().reserve(mm_count());
    Stage1Data::nil.as_mutable_embedded_words().resize(mm_count());
    Stage1Data::nil.as_mutable_synonyms().resize(mm_count());
    Stage1Data::nil.as_mutable_antonyms().resize(mm_count());
    Stage1Data::nil.as_mutable_walled().resize(mm_count());
    run(tasks_after_saving());

    return 0;
}
