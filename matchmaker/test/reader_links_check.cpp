// reader_links_check <basespec> <datasets dir>
// The data reader's linking on a dictionary of the test's choice: reads the words of the basespec's entries,
// datasets of the datasets directory, so the word table holds the words of the ones that add words.
// Then links each dataset with links and adds the reflections, as the reader does, and prints the count
// of terms and each term with its synonyms and antonyms in the order the reader keeps them, the order
// the library gives them in.

#include <iostream>
#include <string>
#include <vector>

#include <basespec.h>
#include <fill_reflections.h>
#include <SerialTask.h>
#include <ArrayData.h>
#include <terms.h>



namespace
{
    void run(SerialTask::Type task)
    {
        SerialTask::reset_progress(task);
        if (!task.as_run()(task))
            exit(1);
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
    if (argc != 3)
    {
        std::cerr << "usage: reader_links_check <basespec> <datasets dir>" << std::endl;
        return 2;
    }
    std::string refusal;
    if (!basespec::load(argv[1], argv[2], basespec::name(), basespec::entries(), refusal))
    {
        std::cerr << argv[1] << ": " << refusal << std::endl;
        return 1;
    }

    basespec::read(run);
    ArrayData::nil.as_mutable_synonyms().resize(mm_count());
    ArrayData::nil.as_mutable_antonyms().resize(mm_count());
    ArrayData::nil.as_mutable_walled().resize(mm_count());
    basespec::link(run);
    if (!fill_reflections(SerialTask::fill_spc_reflections::grab()))
        return 1;

    std::cout << mm_count() << " terms\n";
    for (int index = 0; index < mm_count(); ++index)
    {
        std::cout << "[" << mm_at(index, nullptr) << "]";
        print("syn", ArrayData::nil.as_synonyms()[index]);
        print("ant", ArrayData::nil.as_antonyms()[index]);
        std::cout << "\n";
    }
    return 0;
}
