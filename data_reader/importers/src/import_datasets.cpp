#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <dataset.h>
#include <encoding.h>
#include <Import.h>



void print_usage();



int main(int argc, char ** argv)
{
    if (Import::variants_by_string().empty())
    {
        std::cout << "no importer is linked into this program" << std::endl;
        return 1;
    }
    if (argc < 3)
    {
        print_usage();
        return 2;
    }
    std::filesystem::path const data_dir{argv[1]};
    std::filesystem::path const output_dir{argv[2]};

    std::vector<Import::Type> imports;
    for (int i = 3; i < argc; ++i)
    {
        Import::Type const import = Import::from_string(argv[i]);
        if (import.is_nil())
        {
            std::cout << "unknown dataset: " << argv[i] << std::endl;
            print_usage();
            return 2;
        }
        imports.push_back(import);
    }
    if (imports.empty())
        imports = Import::variants_by_string();

    std::filesystem::create_directories(output_dir);

    for (auto const & import : imports)
    {
        std::filesystem::path const source = data_dir / import.as_file();
        std::ifstream file{source, std::ios::binary};
        if (!file)
        {
            std::cout << "cannot read " << source.string() << std::endl;
            return 1;
        }
        std::stringstream bytes;
        bytes << file.rdbuf();

        dataset::Contributions contributions;
        std::string text;
        std::string error;
        if (!encoding::to_utf8(import.as_encoding(), bytes.str(), text, error) ||
                !import.as_run()(import, text, contributions, error))
        {
            std::cout << source.string() << ": " << error << std::endl;
            return 1;
        }
        if (!contributions.refused().empty())
        {
            std::cout << source.string() << ": '" << contributions.refused()
                      << "' can't be a word, since its variant name doesn't spell it back" << std::endl;
            return 1;
        }

        std::vector<std::pair<std::string, std::string>> attributes{
            {"dataset", import.as_string()},
            {"source", import.as_source()},
        };
        if (!import.as_license().empty())
            attributes.emplace_back("license", import.as_license());

        std::filesystem::path const path = output_dir / (import.as_string() + ".txt");
        if (!contributions.save(path.string(), attributes))
        {
            std::cout << "cannot write " << path.string() << std::endl;
            return 1;
        }

        size_t synonyms{0};
        size_t antonyms{0};
        for (auto const & word : contributions.words())
        {
            synonyms += word.syn.size();
            antonyms += word.ant.size();
        }
        std::cout << import << ": " << contributions.words().size() << " words, " << synonyms
                  << " synonyms, " << antonyms << " antonyms, " << contributions.skipped()
                  << " spellings skipped" << std::endl;
    }

    return 0;
}



void print_usage()
{
    std::cout << "program expects 2 or more arguments:\n"
              << "    [1]  data directory, holding the unpacked sources\n"
              << "    [2]  output directory, where each dataset is written as <dataset>.txt\n"
              << "    [3]  datasets (optional, defaults to all), any of:";
    for (auto const & import : Import::variants_by_string())
        std::cout << " " << import;
    std::cout << std::endl;
}
