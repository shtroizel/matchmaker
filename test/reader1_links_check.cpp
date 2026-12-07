// reader1_links_check <datasets dir> <dictionary dataset>...
// The data reader's link tasks on a dictionary of the test's choice: the word table gets the words of the
// dictionary datasets named, files of the datasets directory. Runs every task after saving that names
// datasets and then the reflections, as the reader does, and prints the count of terms and each term
// with its synonyms and antonyms in the order the reader keeps them, the order the library gives them in.

#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <dataset.h>
#include <fill_reflections.h>
#include <SerialTask.h>
#include <Stage0Data.h>
#include <Stage1Data.h>
#include <terms.h>



namespace
{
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
                Stage0Data::words().add(word.spelling);
        return true;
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

    select_books("all");
    Stage0Data::datasets_dir() = datasets_dir;
    Stage1Data::nil.as_mutable_synonyms().resize(mm_count());
    Stage1Data::nil.as_mutable_antonyms().resize(mm_count());
    Stage1Data::nil.as_mutable_walled().resize(mm_count());
    bool saved{false};
    for (auto const & task : SerialTask::variants_by_index())
    {
        if (saved && !task.as_datasets_vect().empty() && !task.as_run()(task))
            return 1;
        saved = saved || task == SerialTask::saving_spc_matchables::grab();
    }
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
