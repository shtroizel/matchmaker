// reader_header_check <data dir> <work dir>
// Adds a few words as the data reader's sources add them, two of the sources only annotating, then
// saves, as the reader does once it has read, and prints the leaf list, each leaf's first index and each
// leaf header written (test/fixtures/reader/expected/header). The words are ones the fixture data lacks:
// a word of two sources has the parts of speech of both and its flags in the order the sources set them,
// a source that only annotates adds no word, and a word with a byte outside printable ASCII is passed
// over.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include <matchmaker/data_reader_common.h>
#include <matchmaker/parts_of_speech.h>

#include <ArrayData.h>
#include <SerialTask.h>
#include <WordData.h>



namespace
{
    using Attribute = WordData::word_attribute::Type;


    void add(
        std::string const & word,
        bool adds,
        std::vector<Attribute> const & attributes = {},
        std::vector<parts_of_speech::Type> const & pos = {}
    )
    {
        WordData::word_attribute::Flags attribute_flags;
        for (auto const & attribute : attributes)
            attribute_flags.set(attribute);
        parts_of_speech::Flags pos_flags;
        for (auto const & part : pos)
            pos_flags.set(part);
        WordData::add_word(word, attribute_flags, adds, pos_flags);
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
    WordData::data_dir() = argv[1];
    WordData::output_dir() = (work / "out").string();
    WordData::leaves_filename() = (work / "leaf_list").string();
    ArrayData::nil.as_mutable_workspace_dir() = work.string();
    ArrayData::nil.as_mutable_array_form() = array_files::Form::text;

    namespace attribute = WordData::word_attribute;

    // the reader's progress output goes to stderr, leaving stdout for the result
    auto * const out = std::cout.rdbuf(std::cerr.rdbuf());
    SerialTask::reset_progress();

    // a book, three word lists and the parts of speech
    add("Q", true, {attribute::phrase::grab()});
    add("don't", true);
    add("run", true);
    add("caf\xe9", true, {attribute::invisible_ascii::grab()});
    add("Pat", true, {attribute::name::grab(), attribute::female_name::grab()});
    add("Pat", true, {attribute::name::grab(), attribute::male_name::grab()});
    add("Q", true, {attribute::acronym::grab()});
    add("run", true, {}, {parts_of_speech::N::grab()});
    add("run", true, {}, {parts_of_speech::V::grab(), parts_of_speech::i::grab()});
    // two word lists that only annotate
    add("zebra", false);
    add("ice cream", false, {attribute::compound::grab()});
    add("Pat", false, {attribute::compound::grab()});
    // the dataset written by hand
    add("Shtroizel", true, {attribute::name::grab()}, {parts_of_speech::N::grab()});
    add("shtroizel", true, {attribute::name::grab()}, {parts_of_speech::N::grab()});

    auto const saving = SerialTask::saving_spc_matchables::grab();
    saving.as_run()(saving);
    std::cout.rdbuf(out);

    print(work / "leaf_list", "leaf list");
    print(work / "generated_src" / "arrays" / "leaf_firsts.inc", "leaf firsts");
    std::vector<std::filesystem::path> headers;
    for (auto const & entry : std::filesystem::recursive_directory_iterator(work / "out"))
        if (entry.path().extension() == ".h")
            headers.push_back(entry.path());
    std::sort(headers.begin(), headers.end());
    for (auto const & header : headers)
        print(header, header.filename().string());
    return 0;
}
