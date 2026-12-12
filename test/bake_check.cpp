// bake_check <work dir>: what a fork bakes into, its parent and its collection each written as matchable
// text and the result saved as a dataset is; what the bake refuses, and that it leaves its result as it
// was then; and the SHA-256 of known texts and of a file
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <bake.h>
#include <dataset.h>
#include <sha256.h>



namespace
{
    int failures{0};
    std::filesystem::path work_dir;

    void expect(bool ok, std::string const & what)
    {
        if (!ok && ++failures <= 40)
            std::cout << "FAIL: " << what << std::endl;
    }


    // the properties of a matchable of a dataset's file
    std::string properties(std::string const & matchable)
    {
        return "matchable " + matchable + "\n"
               "  names strings\n"
               "  property int8_t pos\n"
               "  property int8_t is_name\n"
               "  property int8_t is_male_name\n"
               "  property int8_t is_female_name\n"
               "  property int8_t is_place\n"
               "  property int8_t is_compound\n"
               "  property int8_t is_acronym\n"
               "  property int8_t is_phrase\n"
               "  property " + matchable + "::Type syn\n"
               "  property " + matchable + "::Type ant\n";
    }


    std::string const parent_head{
        "# matchable text 1\nattribute dataset p\n" + properties("contributions")};


    // a pos with a 1 for each part of speech at these places of the parts' order by name
    std::string pos(std::vector<size_t> const & places)
    {
        std::string list{"pos[]="};
        for (size_t part = 0; part < parts_of_speech::variants_by_string().size(); ++part)
        {
            bool const set = std::find(places.begin(), places.end(), part) != places.end();
            list += std::string{part == 0 ? "" : ","} + (set ? "1" : "0");
        }
        return list;
    }


    std::string part(size_t place)
    {
        return parts_of_speech::variants_by_string()[place].as_string();
    }


    std::string written(std::filesystem::path const & path, std::string const & text)
    {
        std::filesystem::create_directories(path.parent_path());
        std::ofstream{path, std::ios::binary} << text;
        return path.string();
    }


    std::string slurp(std::filesystem::path const & path)
    {
        std::ifstream file{path, std::ios::binary};
        std::stringstream bytes;
        bytes << file.rdbuf();
        return bytes.str();
    }


    // Bakes the fork t, of these contributions and corrections, onto the parent p of these words, in a
    // folder of its own, into contributions that hold a word, and gives the error. The words are the lines
    // of the dataset it is saved as, without its attributes and properties, and are kept the way they
    // were when the bake refuses
    std::string baked_words(
        std::string const & folder,
        std::string const & parent_words,
        std::string const & contributions,
        std::string const & corrections,
        std::string & words
    )
    {
        std::filesystem::path const dir = work_dir / folder;
        dataset::Contributions parent;
        std::vector<std::pair<std::string, std::string>> attributes;
        std::string error;
        bool ok = parent.load(written(dir / "parent" / "p", parent_head + parent_words), attributes, error);
        expect(ok, folder + ": the parent loads: " + error);

        std::string const fork_text{"# matchable text 1\nattribute dataset t\nattribute parent p " +
                                    std::string(64, 'a') + "\n" + properties("contributions") +
                                    contributions + properties("corrections") + corrections};
        dataset::Collection fork;
        ok = fork.load(written(dir / "fork" / "t", fork_text), error);
        expect(ok, folder + ": the fork loads: " + error);

        dataset::Contributions baked;
        baked.add("kept");
        error = "an earlier error";
        ok = dataset::bake(parent, fork, baked, error);
        expect(ok == error.empty(),
               folder + ": bake() gave " + (ok ? "true" : "false") + " and the error '" + error + "'");
        std::filesystem::path const saved = dir / "baked" / "t";
        std::filesystem::create_directories(saved.parent_path());
        expect(baked.save(saved.string(), fork.attributes), folder + ": the baked words save");
        std::string const text = slurp(saved);
        std::string const last{properties("contributions")};
        size_t const at = text.find(last);
        expect(text.rfind("# matchable text 1\nattribute dataset t\nattribute parent p ", 0) == 0 &&
                   at != std::string::npos,
               folder + ": the baked file starts with the fork's attributes and a dataset's properties:\n" +
                   text);
        words = at == std::string::npos ? text : text.substr(at + last.size());
        return error;
    }


    void check_baked(
        std::string const & folder,
        std::string const & parent_words,
        std::string const & contributions,
        std::string const & corrections,
        std::string const & expected
    )
    {
        std::string words;
        std::string const error = baked_words(folder, parent_words, contributions, corrections, words);
        expect(error.empty() && words == expected,
               folder + ": got '" + error + "'\n" + words + "expected\n" + expected);
    }


    void check_refused(
        std::string const & folder,
        std::string const & parent_words,
        std::string const & contributions,
        std::string const & corrections,
        std::string const & refusal
    )
    {
        std::string words;
        std::string const error = baked_words(folder, parent_words, contributions, corrections, words);
        expect(error == refusal, folder + ": got '" + error + "', expected '" + refusal + "'");
        expect(words == "kept\n",
               folder + ": the bake that refuses leaves its result as it was:\n" + words);
    }


    void check_bakes()
    {
        std::string const parent{
            "about  " + pos({0, 4}) + "  is_name=1  is_place=1  syn[]=around,near\n"
            "around  syn[]=about,near\n"
            "near  ant[]=far\n"
            "far\n"
            "happy  ant[]=glad,sad\n"
            "glad\n"
            "sad  ant[]=happy\n"};

        check_baked("unchanged", parent, "", "", parent);
        check_baked("word_removed", parent, "", "around\n",
                    "about  " + pos({0, 4}) + "  is_name=1  is_place=1  syn[]=near\n"
                    "near  ant[]=far\n"
                    "far\n"
                    "happy  ant[]=glad,sad\n"
                    "glad\n"
                    "sad  ant[]=happy\n");
        check_baked("values_removed", parent, "", "about  " + pos({4}) + "  is_place=1\n",
                    "about  " + pos({0}) + "  is_name=1  syn[]=around,near\n"
                    "around  syn[]=about,near\n"
                    "near  ant[]=far\n"
                    "far\n"
                    "happy  ant[]=glad,sad\n"
                    "glad\n"
                    "sad  ant[]=happy\n");
        check_baked("links_removed", parent, "",
                    "happy  ant[]=glad,sad\nglad  ant[]=happy\nsad  ant[]=happy\n"
                    "about  syn[]=around\naround  syn[]=about\n",
                    "about  " + pos({0, 4}) + "  is_name=1  is_place=1  syn[]=near\n"
                    "around  syn[]=near\n"
                    "near  ant[]=far\n"
                    "far\n"
                    "happy\n"
                    "glad\n"
                    "sad\n");
        check_baked("contributed",
                    parent,
                    "new  syn[]=about,near\n"
                    "about  is_male_name=1  syn[]=new\n"
                    "near\n"
                    "far  " + pos({1}) + "  ant[]=near\n"
                    "newer  is_phrase=1\n",
                    "around\n",
                    "about  " + pos({0, 4}) + "  is_name=1  is_male_name=1  is_place=1  syn[]=near,new\n"
                    "near  ant[]=far\n"
                    "far  " + pos({1}) + "  ant[]=near\n"
                    "happy  ant[]=glad,sad\n"
                    "glad\n"
                    "sad  ant[]=happy\n"
                    "new  syn[]=about,near\n"
                    "newer  is_phrase=1\n");
        check_baked("contributed_again", parent,
                    "about  " + pos({0}) + "  is_name=1  syn[]=near\nnear\n", "", parent);

        check_refused("parent_lacks_word", parent, "", "about\nnope\n",
                      "corrections, 'nope': removes nothing, since the parent has no 'nope'");
        check_refused("parent_lacks_part", parent, "", "about  " + pos({0, 1}) + "\n",
                      "corrections, 'about': removes the part of speech " + part(1) +
                          ", which the parent's 'about' doesn't have");
        check_refused("parent_lacks_flag", parent, "", "about  is_name=1  is_phrase=1\n",
                      "corrections, 'about': removes is_phrase, which the parent's 'about' doesn't have");
        check_refused("parent_lacks_link", parent, "", "near  syn[]=far\nfar  syn[]=near\n",
                      "corrections, 'near': removes the syn link to 'far', which the parent has neither "
                      "way");
        check_refused("removed_word_added", parent, "new  syn[]=far\nfar\n", "far\n",
                      "'far': adds the word, which its corrections remove");
        check_refused("removed_part_added", parent,
                      "about  " + pos({4}) + "\n", "about  " + pos({4}) + "\n",
                      "'about': adds the part of speech " + part(4) + ", which its corrections remove");
        check_refused("removed_flag_added", parent, "about  is_place=1\n", "about  is_place=1\n",
                      "'about': adds is_place, which its corrections remove");
        check_refused("removed_link_added", parent, "sad\nhappy  ant[]=sad\n",
                      "happy  ant[]=sad\nsad  ant[]=happy\n",
                      "'happy': adds the ant link to 'sad', which its corrections remove");
        check_refused("removed_link_added_back", parent, "glad  ant[]=happy\nhappy\n",
                      "happy  ant[]=glad\nglad  ant[]=happy\n",
                      "'glad': adds the ant link to 'happy', which its corrections remove");
    }


    void check_sha256()
    {
        std::vector<std::pair<std::string, std::string>> const known{
            {"", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
            {"abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
            {"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
             "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"},
            {"abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopq"
             "klmnopqrlmnopqrsmnopqrstnopqrstu",
             "cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1"},
            {std::string(1000000, 'a'), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"},
        };
        for (auto const & [text, digest] : known)
            expect(sha256::of(text) == digest,
                   "the SHA-256 of " + std::to_string(text.size()) + " bytes: got " + sha256::of(text) +
                       ", expected " + digest);

        // a's of each length around the end of a block: from 56 bytes on, the bit count needs a block of
        // its own
        std::vector<std::pair<size_t, std::string>> const edges{
            {55, "9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318"},
            {56, "b35439a4ac6f0948b6d6f9e3c6af0f5f590ce20f1bde7090ef7970686ec6738a"},
            {63, "7d3e74a05d7db15bce4ad9ec0658ea98e3f06eeecf16b4c6fff2da457ddc2f34"},
            {64, "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb"},
            {119, "31eba51c313a5c08226adf18d4a359cfdfd8d2e816b13f4af952f7ea6584dcfb"},
            {120, "2f3d335432c70b580af0e8e1b3674a7c020d683aa5f73aaaedfdc55af904c21c"},
        };
        for (auto const & [length, digest] : edges)
            expect(sha256::of(std::string(length, 'a')) == digest,
                   "the SHA-256 of " + std::to_string(length) + " a's: got " +
                       sha256::of(std::string(length, 'a')) + ", expected " + digest);

        std::filesystem::path const file = work_dir / "sha256" / "abc";
        written(file, "abc");
        expect(sha256::of_file(file.string()) == known[1].second, "of_file() hashes the file's bytes");
        expect(sha256::of_file((work_dir / "sha256" / "none").string()).empty(),
               "of_file() gives nothing for a file that isn't there");
    }
}



int main(int argc, char ** argv)
{
    if (argc != 2)
    {
        std::cout << "usage: bake_check <work dir>" << std::endl;
        return 2;
    }
    work_dir = argv[1];
    std::filesystem::remove_all(work_dir);
    std::filesystem::create_directories(work_dir);

    check_bakes();
    check_sha256();

    std::cout << (failures == 0 ? "ok" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
