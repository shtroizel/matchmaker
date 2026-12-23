#include <read_datasets.h>

#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <basespec.h>
#include <dataset.h>
#include <WordData.h>



bool read_dataset(SerialTask::Type task)
{
    basespec::Entry & entry = basespec::entry(task.as_dataset());
    dataset::Contributions contributions;
    std::vector<std::pair<std::string, std::string>> attributes;
    std::string error;
    if (!contributions.load(entry.dataset.string(), attributes, error))
    {
        std::cout << "\n" << entry.dataset.string() << ": " << error << std::endl;
        std::exit(1);
    }

    task.set_goal(contributions.words().size());
    task.set_progress(0);
    bool linked{entry.wall};
    for (auto const & word : contributions.words())
    {
        ++task.as_mutable_progress();
        linked = linked || !word.syn.empty() || !word.ant.empty();
        if (!dataset::printable(word.spelling))
            continue;

        WordData::word_attribute::Flags attributes_of_word;
        for (auto const & flag : word.flags.currently_set())
            attributes_of_word.set(WordData::word_attribute::from_string(flag.as_string()));
        WordData::add_word(word.spelling, attributes_of_word, !entry.annotate_only, word.pos);
        SerialTask::check_progress(task);
    }
    if (linked)
        entry.kept = std::move(contributions);
    return true;
}
