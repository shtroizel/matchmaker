// leaf_round_trip_check <dir of leaf headers> <out dir>
// Loads every leaf header under a directory with MatchableMaker and saves it again into the out dir: each
// must come back byte for byte, so a file that is loaded and saved unchanged stays the file it was. The
// directory can be any build's generated_matchables, a full build's included.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include <matchable/MatchableMaker.h>



namespace
{
    std::string slurp(std::filesystem::path const & path)
    {
        std::ifstream f{path, std::ios::binary};
        std::stringstream s;
        s << f.rdbuf();
        return s.str();
    }
}



int main(int argc, char ** argv)
{
    if (argc != 3)
    {
        std::cout << "usage: leaf_round_trip_check <dir of leaf headers> <out dir>" << std::endl;
        return 2;
    }
    std::filesystem::path const out_dir{argv[2]};
    std::filesystem::remove_all(out_dir);
    std::filesystem::create_directories(out_dir);

    int headers{0};
    int failures{0};
    for (auto const & entry : std::filesystem::recursive_directory_iterator(argv[1]))
    {
        if (!entry.is_regular_file() || entry.path().extension() != ".h")
            continue;
        ++headers;

        matchable::MatchableMaker mm;
        std::string reason;
        matchable::load__status::Type const loaded = mm.load(entry.path().string(), reason);
        if (loaded != matchable::load__status::success::grab())
        {
            ++failures;
            std::cout << "FAIL: loading " << entry.path() << ": " << loaded << ": " << reason << std::endl;
            continue;
        }
        std::filesystem::path const again = out_dir / entry.path().filename();
        matchable::save__status::Type const saved = mm.save_as(
            again.string(),
            {matchable::save__content::matchables::grab()},
            matchable::save__grow_mode::wrap::grab()
        );
        if (saved != matchable::save__status::success::grab())
        {
            ++failures;
            std::cout << "FAIL: saving " << again << ": " << saved << std::endl;
        }
        else if (slurp(entry.path()) != slurp(again))
        {
            ++failures;
            std::cout << "FAIL: " << entry.path() << " came back as another file, " << again << std::endl;
        }
    }
    if (headers == 0)
    {
        ++failures;
        std::cout << "FAIL: no leaf headers under " << argv[1] << std::endl;
    }

    std::cout << headers << " leaf headers, " << failures << " problems" << std::endl;
    return failures == 0 ? 0 : 1;
}
