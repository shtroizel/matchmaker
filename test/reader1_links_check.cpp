// reader1_links_check <datasets dir> <dictionary dataset>...
// The stage 1 reader's link tasks with no library: the dictionary is the words of the dictionary datasets
// named, files of the datasets directory, in term order, and the mm_ functions the tasks call answer from
// it as libmatchmaker does, which the checks of lookup_checks.h hold it to. Runs every task that names
// datasets and then the reflections, as the reader does, and prints the count of terms and each term
// with its synonyms and antonyms in the order the reader keeps them, the order the library gives them in.

#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <matchmaker/matchmaker.h>
#include <matchmaker/word_order.h>

#include <dataset.h>
#include <fill_reflections.h>
#include <read_links.h>
#include <SerialTask.h>
#include <Stage1Data.h>

#include "lookup_checks.h"



namespace
{
    std::vector<std::string> & terms()
    {
        static std::vector<std::string> in_term_order;
        return in_term_order;
    }



    bool add_terms(std::string const & path)
    {
        dataset::Contributions contributions;
        std::vector<std::pair<std::string, std::string>> attributes;
        std::string error;
        if (!contributions.load(path, attributes, error))
        {
            std::cerr << path << ": " << error << std::endl;
            return false;
        }
        for (auto const & word : contributions.words())
            if (dataset::printable(word.spelling))
                terms().push_back(word.spelling);
        return true;
    }



    lookup_checks::Dictionary dictionary()
    {
        return {
            [] { return mm_count(); },
            [](int index) { return std::string{mm_at(index, nullptr)}; },
            [](std::string const & word, bool & found) { return mm_lookup(word.c_str(), &found); },
            [](std::string const & word, int & start, int & length)
                { mm_lookup_any_case(word.c_str(), &start, &length); },
        };
    }



    void print(char const * label, std::vector<int> const & links)
    {
        if (links.empty())
            return;
        std::cout << " " << label << "=[";
        for (size_t i = 0; i < links.size(); ++i)
            std::cout << (i == 0 ? "" : ", ") << mm_at(links[i], nullptr);
        std::cout << "]";
    }
}



int mm_count()
{
    return static_cast<int>(terms().size());
}



char const * mm_at(int index, int * length)
{
    static std::string const none;
    std::string const & term = index >= 0 && index < mm_count() ? terms()[index] : none;
    if (nullptr != length)
        *length = static_cast<int>(term.size());
    return term.c_str();
}



int mm_lookup(char const * term, bool * found)
{
    std::string const word{term};
    auto const place = std::lower_bound(terms().begin(), terms().end(), word, mm_word_less);
    *found = place != terms().end() && *place == word;
    return static_cast<int>(place - terms().begin());
}



void mm_lookup_any_case(char const * term, int * start, int * length)
{
    auto const forms = std::equal_range(
        terms().begin(), terms().end(), std::string{term},
        [](std::string const & l, std::string const & r)
            { return mm_word_key_compare(l.data(), l.size(), r.data(), r.size()) < 0; }
    );
    *start = static_cast<int>(forms.first - terms().begin());
    *length = static_cast<int>(forms.second - forms.first);
}



int main(int argc, char ** argv)
{
    if (argc < 3)
    {
        std::cerr << "usage: reader1_links_check <datasets dir> <dictionary dataset>..." << std::endl;
        return 2;
    }
    std::string const datasets_dir{argv[1]};
    for (int i = 2; i < argc; ++i)
        if (!add_terms(datasets_dir + "/" + argv[i]))
            return 1;
    std::sort(terms().begin(), terms().end(), mm_word_less);
    terms().erase(std::unique(terms().begin(), terms().end()), terms().end());

    int problems{0};
    auto const problem =
        [&problems](std::string const & message)
        {
            ++problems;
            std::cerr << message << std::endl;
        };
    lookup_checks::terms(dictionary(), problem);
    lookup_checks::lookup(dictionary(), problem);
    lookup_checks::lookup_any_case(dictionary(), problem);
    if (problems > 0)
        return 1;

    select_books("all");
    Stage1Data::nil.as_mutable_datasets_dir() = datasets_dir;
    Stage1Data::nil.as_mutable_synonyms().resize(mm_count());
    Stage1Data::nil.as_mutable_antonyms().resize(mm_count());
    Stage1Data::nil.as_mutable_walled().resize(mm_count());
    for (auto const & task : SerialTask::variants_by_index())
        if (!task.as_datasets_vect().empty() && !task.as_run()(task))
            return 1;
    if (!fill_reflections(SerialTask::fill_spc_reflections::grab()))
        return 1;

    std::cout << mm_count() << " terms\n";
    for (int index = 0; index < mm_count(); ++index)
    {
        std::cout << "[" << mm_at(index, nullptr) << "]";
        print("syn", Stage1Data::nil.as_synonyms()[index]);
        print("ant", Stage1Data::nil.as_antonyms()[index]);
        std::cout << "\n";
    }
    return 0;
}
