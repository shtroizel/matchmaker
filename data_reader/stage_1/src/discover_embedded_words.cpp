#include "discover_embedded_words.h"

#include <iostream>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#ifdef Q_ONLY
    #include <matchmaker_q/matchmaker.h>
#else
    #include <matchmaker/matchmaker.h>
#endif

#include "embedded_split.h"
#include "Stage1Data.h"



std::mutex progress_mutex;



void discover_embedded(SerialTask::Type task, std::vector<int> const & word_indexes);



bool discover_embedded_words(SerialTask::Type task)
{
    // create vector of indexes for each thread
    int const CPU_COUNT = Stage1Data::nil.as_thread_count();
    std::vector<std::vector<int>> dealt_word_indexes;
    dealt_word_indexes.reserve(CPU_COUNT);
    for (int i = 0; i < CPU_COUNT; ++i)
        dealt_word_indexes.push_back(std::vector<int>());

    // deal out words to each thread
    int i = 0;
    for (int w : Stage1Data::nil.as_mutable_by_longest())
    {
        dealt_word_indexes[i].push_back(w);
        ++i;
        if (i >= CPU_COUNT)
            i = 0;
    }

    task.set_goal(Stage1Data::nil.as_by_longest().size());
    task.set_progress(0);

    // los gehts
    std::vector<std::thread> threads;
    for (auto const & deal : dealt_word_indexes)
        threads.emplace_back(std::thread([&](){ discover_embedded(task, deal); }));

    for (auto & t : threads)
        t.join();

    return true;
}



void discover_embedded(SerialTask::Type task, std::vector<int> const & word_indexes)
{
    IndexTable & embedded_words = Stage1Data::nil.as_mutable_embedded_words();

    std::string spelling;
    auto const lookup = [&](std::string_view piece)
    {
        spelling.assign(piece);
        bool found{false};
        int const index{mm_lookup(spelling.c_str(), &found)};
        return found ? index : -1;
    };
    std::vector<int> pieces;

    for (int word_index : word_indexes)
    {
        int word_len = 0;
        char const * word = mm_at(word_index, &word_len);
        if (embedded_split::split(std::string_view{word, (size_t) word_len}, lookup, pieces))
            embedded_words[word_index] = pieces;

        std::lock_guard<std::mutex> const lock(progress_mutex);
        ++task.as_mutable_progress();
        SerialTask::check_progress(task);
    }
}
