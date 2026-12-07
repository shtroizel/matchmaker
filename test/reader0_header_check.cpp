// reader0_header_check <data dir> <work dir>
// Adds a few words as the stage 0 reader's tasks add them, in the dictionary mode reduced, then saves, as
// the reader does last, and prints the leaf list and each leaf header written
// (test/fixtures/reader0/expected/header). The words are ones the fixture data lacks: a word of two
// sources has the parts of speech of both and its flags in the order the sources set them, a source that
// only annotates adds no word, and a word with a byte outside printable ASCII is passed over.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include <matchmaker/data_reader_common.h>
#include <matchmaker/parts_of_speech.h>

#include <SerialTask.h>
#include <Stage0Data.h>



namespace
{
    using Attribute = Stage0Data::word_attribute::Type;


    void add(
        std::string const & word,
        SerialTask::Type task,
        std::vector<Attribute> const & attributes = {},
        std::vector<parts_of_speech::Type> const & pos = {}
    )
    {
        Stage0Data::word_attribute::Flags attribute_flags;
        for (auto const & attribute : attributes)
            attribute_flags.set(attribute);
        parts_of_speech::Flags pos_flags;
        for (auto const & part : pos)
            pos_flags.set(part);
        Stage0Data::add_word(word, attribute_flags, task, pos_flags);
    }


    void print(std::filesystem::path const & path, std::string const & title)
    {
        std::ifstream file{path, std::ios::binary};
        std::cout << "== " << title << "\n"
                  << std::string{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    }
}



int main(int argc, char ** argv)
{
    if (argc != 3)
    {
        std::cerr << "usage: " << argv[0] << " <data dir> <work dir>" << std::endl;
        return 2;
    }

    std::filesystem::path const work{argv[2]};
    std::filesystem::remove_all(work);
    std::filesystem::create_directories(work / "out");
    Stage0Data::data_dir() = argv[1];
    Stage0Data::output_dir() = (work / "out").string();
    Stage0Data::leaves_filename() = (work / "leaf_list").string();
    Stage0Data::dictionary_mode() = dictionary_usage::reduced::grab();

    namespace attribute = Stage0Data::word_attribute;
    auto const crumbs = SerialTask::reading_spc_Crumbs::grab();
    auto const single = SerialTask::reading_spc_3201_spc__parl_SINGLE_parr_::grab();
    auto const compound = SerialTask::reading_spc_3201_spc__parl_COMPOUND_parr_::grab();
    auto const common = SerialTask::reading_spc_3201_spc__parl_COMMON_parr_::grab();
    auto const female_names = SerialTask::reading_spc_3201_spc__parl_NAMES_mns_F_parr_::grab();
    auto const male_names = SerialTask::reading_spc_3201_spc__parl_NAMES_mns_M_parr_::grab();
    auto const acronyms = SerialTask::reading_spc_3201_spc__parl_ACRONYMS_parr_::grab();
    auto const parts = SerialTask::reading_spc_3203::grab();

    // the reader's progress output goes to stderr, leaving stdout for the result
    auto * const out = std::cout.rdbuf(std::cerr.rdbuf());
    SerialTask::reset_progress();

    add("Q", crumbs, {attribute::phrase::grab()});
    add("don't", common);
    add("run", common);
    add("caf\xe9", common, {attribute::invisible_ascii::grab()});
    add("Pat", female_names, {attribute::name::grab(), attribute::female_name::grab()});
    add("Pat", male_names, {attribute::name::grab(), attribute::male_name::grab()});
    add("Q", acronyms, {attribute::acronym::grab()});
    add("run", parts, {}, {parts_of_speech::N::grab()});
    add("run", parts, {}, {parts_of_speech::V::grab(), parts_of_speech::i::grab()});
    // in the mode reduced these two sources only annotate
    add("zebra", single);
    add("ice cream", compound, {attribute::compound::grab()});
    add("Pat", compound, {attribute::compound::grab()});

    auto const saving = SerialTask::saving_spc_matchables::grab();
    saving.as_run()(saving);
    std::cout.rdbuf(out);

    print(work / "leaf_list", "leaf list");
    std::vector<std::filesystem::path> headers;
    for (auto const & entry : std::filesystem::recursive_directory_iterator(work / "out"))
        if (entry.path().extension() == ".h")
            headers.push_back(entry.path());
    std::sort(headers.begin(), headers.end());
    for (auto const & header : headers)
        print(header, header.filename().string());
    return 0;
}
