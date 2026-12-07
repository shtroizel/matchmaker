#include "write_relations.h"

#include <string>
#include <vector>

#include "Stage1Data.h"
#include "write_array.h"



// writes one kind of link, each term's list of alphabetic indexes, in blocks of terms
static bool write_relation(std::string const & name, IndexTable const & lists, SerialTask::Type task)
{
    std::vector<int> term_ints;
    term_ints.reserve(lists.size());
    for (auto const & list : lists)
        term_ints.push_back((int) list.size());
    return write_term_blocks(
        name, name + "_shift", term_ints,
        [&](int term, std::vector<int> & block)
        {
            block.insert(block.end(), lists[term].begin(), lists[term].end());
            ++task.as_mutable_progress();
            SerialTask::check_progress(task);
        }
    );
}


bool write_relations(SerialTask::Type task)
{
    IndexTable const & synonyms = Stage1Data::nil.as_synonyms();
    IndexTable const & antonyms = Stage1Data::nil.as_antonyms();
    IndexTable const & embedded = Stage1Data::nil.as_embedded_words();

    task.set_goal(synonyms.size() + antonyms.size() + embedded.size());
    task.set_progress(0);

    return write_relation("synonyms", synonyms, task) &&
           write_relation("antonyms", antonyms, task) &&
           write_relation("embedded", embedded, task);
}
