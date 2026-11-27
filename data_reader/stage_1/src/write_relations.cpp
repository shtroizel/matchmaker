#include "write_relations.h"

#include <string>
#include <vector>

#ifdef Q_ONLY
    #include <matchmaker_q/matchmaker.h>
#else
    #include <matchmaker/matchmaker.h>
#endif

#include "Stage1Data.h"
#include "write_array.h"



// the alphabetic indexes of the words that are in the dictionary
static std::vector<int> indexes_of(std::vector<std::string> const & words)
{
    std::vector<int> indexes;
    for (std::string const & word : words)
    {
        bool found{false};
        int const index = mm_lookup(word.c_str(), &found);
        if (found)
            indexes.push_back(index);
    }
    return indexes;
}


// writes one kind of link, each term's list of alphabetic indexes, in blocks of terms
static bool write_relation(std::string const & name, IndexTable const & lists)
{
    std::vector<int> term_ints;
    term_ints.reserve(lists.size());
    for (auto const & list : lists)
        term_ints.push_back((int) list.size());
    return write_term_blocks(
        name, name + "_shift", term_ints,
        [&](int term, std::vector<int> & block)
            { block.insert(block.end(), lists[term].begin(), lists[term].end()); }
    );
}


bool write_relations(SerialTask::Type task)
{
    SynAntTable const & syn_ant = Stage1Data::nil.as_syn_ant_table();

    task.set_goal(mm_count());
    task.set_progress(0);

    IndexTable synonyms(mm_count());
    IndexTable antonyms(mm_count());
    for (int index = 0; index < mm_count(); ++index)
    {
        int length{0};
        char const * const term = mm_at(index, &length);
        auto const iter = syn_ant.find(std::string(term, length));
        if (iter != syn_ant.end())
        {
            synonyms[index] = indexes_of(iter->second.syn);
            antonyms[index] = indexes_of(iter->second.ant);
        }

        ++task.as_mutable_progress();
        SerialTask::check_progress(task);
    }

    return write_relation("synonyms", synonyms) &&
           write_relation("antonyms", antonyms) &&
           write_relation("embedded", Stage1Data::nil.as_embedded_words()) &&
           write_relation("definitions", Stage1Data::nil.as_definitions());
}
