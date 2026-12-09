#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include <matchmaker/data_reader_common.h>

#include <array_cuts.h>
#include <base.h>
#include <SerialTask.h>
#include <WordData.h>
#include <ArrayData.h>
#include <terms.h>
#include <write_array.h>



namespace
{
    void print_usage()
    {
        std::cout << "program expects 4 to 8 arguments:\n"
                  << "    [1]  data directory: the books and the dataset written by hand\n"
                  << "    [2]  datasets directory: the datasets import_datasets wrote from the data"
                  << " directory\n"
                  << "    [3]  base: the file that lists the datasets and the books to read, the books"
                  << " being of:";
        for (auto v : Buch::variants_by_index())
            std::cout << " " << v;
        std::cout << "\n    [4]  workspace: the directory that gets the leaf headers, the leaf list, the\n"
                  << "         book vocabulary, the generated arrays and ordinal_summation.h\n"
                  << "    [5]  thread count (optional, defaults to the number of hardware threads)\n"
                  << "    [6]  leaf budget (optional, defaults to 170), the most words in a leaf\n"
                  << "    [7]  array budget (optional, defaults to 1000000), the most ints in a compiled"
                  << " file of the generated arrays, at least 1\n"
                  << "    [8]  array form (optional, defaults to binary), the form the library compiles"
                  << " the generated arrays in: binary or text" << std::endl;
    }



    void run(SerialTask::Type task)
    {
        int const magic_number = 58;
        // std::cout << "         1         2         3         4         5         6         7         8\n"
        //           << "12345678901234567890123456789012345678901234567890123456789012345678901234567890"
        //           << std::endl;
        std::string const label = SerialTask::label(task);
        std::cout << "       ------> " << label << std::flush;
        SerialTask::reset_progress(task);
        task.set_progress_steps(magic_number - (int) label.length());
        if (nullptr == task.as_run())
        {
            std::cout << "\nrun function is null!" << std::endl;
            abort();
        }

        if (!task.as_run()(task))
            abort();

        SerialTask::finish_progress(task);
        std::cout << std::endl;
    }



    // the tasks declared after saving matchables: those of the base's books and of no book, linking
    // once for each dataset with links
    void run_tasks_after_saving()
    {
        bool saved{false};
        for (auto const & task : SerialTask::variants_by_index())
        {
            Buch::Type const book = SerialTask::book_of(task);
            if (saved && task == SerialTask::linking::grab())
                base::link(run);
            else if (saved && (book.is_nil() || selected_books().is_set(book)))
                run(task);
            saved = saved || task == SerialTask::saving_spc_matchables::grab();
        }
    }
}



int main(int argc, char ** argv)
{
    if (argc < 5 || argc > 9)
    {
        print_usage();
        return 2;
    }

    std::string const workspace{argv[4]};
    WordData::data_dir() = argv[1];
    WordData::datasets_dir() = argv[2];
    WordData::book_vocab_dir() = workspace + "/book_vocabulary";
    WordData::output_dir() = workspace + "/generated_include/matchmaker/generated_matchables";
    WordData::leaves_filename() = workspace + "/leaf_list";
    ArrayData::nil.as_mutable_workspace_dir() = workspace;

    int thread_count = argc >= 6 ? std::atoi(argv[5]) : (int) std::thread::hardware_concurrency();
    if (thread_count < 1)
        thread_count = 1;
    ArrayData::nil.as_mutable_thread_count() = thread_count;

    if (argc >= 7)
        WordData::leaf_budget() = std::atoi(argv[6]);
    int const array_budget = argc >= 8 ? std::atoi(argv[7]) : 1000000;
    array_files::Form array_form{array_files::Form::binary};
    if (WordData::leaf_budget() < 1 || array_budget < 1 ||
            (argc == 9 && !array_files::parse_form(argv[8], array_form)))
    {
        print_usage();
        return 2;
    }
    ArrayData::nil.as_mutable_array_budget() = array_budget;
    ArrayData::nil.as_mutable_array_form() = array_form;

    std::string refusal;
    if (!base::load(argv[3], argv[1], argv[2], base::name(), base::entries(), refusal))
    {
        std::cout << argv[3] << ": " << refusal << std::endl;
        return 1;
    }
    std::cout << "base: " << base::name() << std::endl;
    std::cout << "leaf budget: " << WordData::leaf_budget() << std::endl;

    std::cout << "books:";
    for (auto const & entry : base::entries())
    {
        if (entry.book.is_nil())
            continue;
        selected_books().set(entry.book);
        std::cout << " " << entry.book;
    }
    std::cout << std::endl;

    // each run writes its leaf headers, its book vocabulary and its arrays anew, so no leaf of other words
    // and no unit of an earlier cut or form stays behind
    for (auto const & written :
            {WordData::output_dir(), WordData::book_vocab_dir(), arrays_dir().string()})
    {
        std::filesystem::remove_all(written);
        std::filesystem::create_directories(written);
    }
    std::filesystem::create_directories(workspace + "/generated_include/matchmaker");
    if (!array_files::write_form(arrays_dir(), array_form) ||
            !write_value("unit_shift", array_cuts::unit_shift(array_budget)))
        return 1;

    base::read(run);
    run(SerialTask::saving_spc_matchables::grab());

    // every word is known from here on, each by its alphabetic index
    ArrayData::nil.as_mutable_by_longest().reserve(mm_count());
    ArrayData::nil.as_mutable_embedded_words().resize(mm_count());
    ArrayData::nil.as_mutable_synonyms().resize(mm_count());
    ArrayData::nil.as_mutable_antonyms().resize(mm_count());
    ArrayData::nil.as_mutable_walled().resize(mm_count());
    run_tasks_after_saving();

    return 0;
}
