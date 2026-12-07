#include <read_datasets.h>

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <dataset.h>
#include <Stage0Data.h>



namespace
{
    dataset::Contributions loaded(std::filesystem::path const & path)
    {
        dataset::Contributions contributions;
        std::vector<std::pair<std::string, std::string>> attributes;
        std::string error;
        if (!contributions.load(path.string(), attributes, error))
        {
            std::cout << "\n" << path.string() << ": " << error << std::endl;
            std::exit(1);
        }
        return contributions;
    }



    void add_words(dataset::Contributions const & contributions, SerialTask::Type task)
    {
        for (auto const & word : contributions.words())
        {
            ++task.as_mutable_progress();
            if (!dataset::printable(word.spelling))
                continue;

            Stage0Data::word_attribute::Flags attributes;
            for (auto const & flag : word.flags.currently_set())
                attributes.set(Stage0Data::word_attribute::from_string(flag.as_string()));
            Stage0Data::add_word(word.spelling, attributes, task, word.pos);
            SerialTask::check_progress(task);
        }
    }
}



bool read_datasets(SerialTask::Type task)
{
    std::vector<dataset::Contributions> datasets;
    size_t words{0};
    for (auto const & name : task.as_datasets_vect())
    {
        datasets.push_back(loaded(std::filesystem::path{Stage0Data::datasets_dir()} / name));
        words += datasets.back().words().size();
    }
    task.set_goal(words);
    task.set_progress(0);
    for (auto const & contributions : datasets)
        add_words(contributions, task);
    return true;
}



void read_dataset(std::filesystem::path const & path, SerialTask::Type task)
{
    add_words(loaded(path), task);
}
