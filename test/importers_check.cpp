// importers_check <work dir> <encodings dir>: the importers' rules on small inputs: the words, parts of
// speech, flags and links each takes from its source, what it passes over and what stops it, how each
// encoding reads its bytes (<encodings dir>/<encoding> holds the characters of the bytes 128 to 255, 16 to
// a line), the text a dataset is saved as, and what loads as a dataset and as a fork
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <matchable/MatchableMaker.h>

#include <dataset.h>
#include <encoding.h>
#include <Import.h>
#include <import_crumbs_hints.h>
#include <import_fallows.h>
#include <import_moby_part_of_speech.h>
#include <import_moby_thesaurus.h>
#include <import_word_list.h>



namespace
{
    using Attributes = std::vector<std::pair<std::string, std::string>>;

    int failures{0};
    std::filesystem::path work_dir;

    void expect(bool ok, std::string const & what)
    {
        if (!ok && ++failures <= 40)
            std::cout << "FAIL: " << what << std::endl;
    }


    std::string joined(std::vector<std::string> const & list)
    {
        std::string text;
        for (size_t i = 0; i < list.size(); ++i)
            text += (i == 0 ? "" : ",") + list[i];
        return text;
    }


    // the spellings of the words at these positions, #<position> for a position that no word has
    std::vector<std::string> spelled(
        dataset::Contributions const & contributions,
        std::vector<int> const & links
    )
    {
        std::vector<std::string> spellings;
        for (int const link : links)
            spellings.push_back(
                link >= 0 && link < static_cast<int>(contributions.words().size())
                    ? contributions.words()[link].spelling
                    : "#" + std::to_string(link)
            );
        return spellings;
    }


    // a line per word: its spelling, then its parts of speech, flags, synonyms and antonyms
    std::string described(dataset::Contributions const & contributions)
    {
        std::string text;
        for (auto const & word : contributions.words())
        {
            text += "[" + word.spelling + "]";
            std::string pos;
            for (auto const & part : parts_of_speech::variants_by_string())
                if (word.pos.is_set(part))
                    pos += part.as_string();
            if (!pos.empty())
                text += " pos=" + pos;
            for (auto const & flag : word_flag::variants_by_index())
                if (word.flags.is_set(flag))
                    text += " " + flag.as_string();
            if (!word.syn.empty())
                text += " syn=" + joined(spelled(contributions, word.syn));
            if (!word.ant.empty())
                text += " ant=" + joined(spelled(contributions, word.ant));
            text += "\n";
        }
        return text;
    }


    // reads the input as the import's encoding, runs the import on it and expects these words, each link
    // the position of one of them, no spelling refused, and the same words back from the dataset they are
    // saved as
    void check(Import::Type import, std::string const & input, std::string const & expected,
               std::string const & what)
    {
        dataset::Contributions contributions;
        std::string text;
        std::string error;
        std::string const where = import.as_string() + ": " + what + ": ";
        expect(encoding::to_utf8(import.as_encoding(), input, text, error) &&
                   import.as_run()(import, text, contributions, error),
               where + "failed with: " + error);
        std::string const got = described(contributions);
        expect(got == expected, where + "got\n" + got + "expected\n" + expected);
        expect(contributions.refusal().empty(), where + "refused with: " + contributions.refusal());

        std::filesystem::path const path = work_dir / "round_trip" / import.as_string();
        std::filesystem::create_directories(path.parent_path());
        dataset::Contributions loaded;
        Attributes attributes;
        expect(contributions.save(path.string(), dataset_attributes(import)) &&
                   loaded.load(path.string(), attributes, error),
               where + "saving and loading failed with: " + error);
        expect(described(loaded) == got && attributes == dataset_attributes(import),
               where + "loaded as\n" + described(loaded));
    }


    // runs the import on input it can't read and expects an error that holds this text
    void check_error(Import::Type import, std::string const & input, std::string const & error_part,
                     std::string const & what)
    {
        dataset::Contributions contributions;
        std::string text;
        std::string error;
        std::string const where = import.as_string() + ": " + what + ": ";
        expect(!(encoding::to_utf8(import.as_encoding(), input, text, error) &&
                     import.as_run()(import, text, contributions, error)),
               where + "read without an error");
        expect(error.find(error_part) != std::string::npos,
               where + "error '" + error + "' lacks '" + error_part + "'");
    }


    // the refusal of a spelling with a control code that stands on this line
    std::string control_code(size_t line)
    {
        return "line " + std::to_string(line) + ": a spelling with a control code can't be a word";
    }


    // runs the import on input that has a spelling which can't be a word and expects this refusal
    void check_refusal(Import::Type import, std::string const & input, std::string const & refusal,
                       std::string const & what)
    {
        dataset::Contributions contributions;
        std::string text;
        std::string error;
        std::string const where = import.as_string() + ": " + what + ": ";
        expect(encoding::to_utf8(import.as_encoding(), input, text, error) &&
                   import.as_run()(import, text, contributions, error),
               where + "failed with: " + error);
        expect(contributions.refusal() == refusal,
               where + "got '" + contributions.refusal() + "', expected '" + refusal + "'");
    }


    std::string slurp(std::filesystem::path const & path)
    {
        std::ifstream f{path, std::ios::binary};
        std::stringstream s;
        s << f.rdbuf();
        return s.str();
    }


    void check_word_lists()
    {
        auto const single = Import::moby_mns_word_mns_single::grab();
        check(single, "b\r\na\r\n\r\nb\r\nc", "[b]\n[a]\n[c]\n",
              "a word per line once, in the order of the lines, the last with or without a line end");
        check(single, "caf\xc3\xa9\nzz\n", "[caf\xc3\xa9]\n[zz]\n", "a word outside ASCII is a word");
        check_refusal(single, "fine\r\n\r\ntab\there\r\ndel\x7f\r\n", control_code(3),
                      "a word with a control code is refused, and the first such line is the one named");
        check_error(single, "fine\r\n\r\ncaf\xc3\xa9\r\nAm\x8elie\r\n", "line 4 isn't UTF-8",
                    "a byte that isn't UTF-8 in a source that states no encoding");
        check(single, "BEA \n lead\n \n", "[BEA ]\n[ lead]\n[ ]\n", "spaces are part of a word");
        check(Import::moby_mns_word_mns_compound::grab(), "ice cream\njig-saw\nabouts\n",
              "[ice cream] compound\n[jig-saw] compound\n[abouts]\n",
              "compound takes a hyphen or a space");
        check(Import::moby_mns_word_mns_compound::grab(), "Am\x8elie\nP\xa1P\nplay d\xd8\n",
              "[Am\xc3\xa9lie]\n[P\xc2\xb0P]\n[play d\xc3\xbf] compound\n",
              "COMPOUND.TXT is read as Mac Roman");
        check(Import::moby_mns_word_mns_names::grab(), "Abbe\n", "[Abbe] name\n", "names");
        check(Import::moby_mns_word_mns_names::grab(), "Am\x82lie\n", "[Am\xc3\xa9lie] name\n",
              "NAMES.TXT is read as code page 437");
        check(Import::moby_mns_word_mns_female_mns_names::grab(), "Thea\n", "[Thea] name female_name\n",
              "female names");
        check(Import::moby_mns_word_mns_male_mns_names::grab(), "Theo\n", "[Theo] name male_name\n",
              "male names");
        check(Import::moby_mns_word_mns_places::grab(), "Abu Dhabi\n", "[Abu Dhabi] place\n", "places");
        check(Import::moby_mns_word_mns_acronyms::grab(), "&c\n", "[&c] acronym\n", "acronyms");
        for (auto const & plain : {Import::moby_mns_word_mns_common::grab(),
                                   Import::moby_mns_word_mns_crosswords::grab(),
                                   Import::moby_mns_word_mns_crosswords_mns_delta::grab()})
            check(plain, "qua\n", "[qua]\n", "a list with no flag");
        check_refusal(single, "fine\n_spc_\nalso fine\n",
                      "line 2: '_spc_' can't be a word, since its variant name doesn't spell it back",
                      "a spelling that its variant name doesn't spell back is refused");
    }


    void check_thesaurus()
    {
        auto const thesaurus = Import::moby_mns_thesaurus::grab();
        check(thesaurus, "about,around,approximately\r\nshtroizel,crumbles\r\nzebra,quagga",
              "[about] syn=around,approximately\n[shtroizel] syn=crumbles\n[zebra] syn=quagga\n[around]\n"
              "[approximately]\n[crumbles]\n[quagga]\n",
              "every field is a word, and a line's first word gets the others as synonyms");
        check(thesaurus, "b,x,Key,a\nkey,y\na\nKey,z,b\n",
              "[b] syn=x,Key,a\n[key] syn=y\n[a]\n[Key] syn=z,b\n[x]\n[y]\n[z]\n",
              "the keys come first, in the order of their lines, then the other words in the order they "
              "first came");
        check(thesaurus, "cackle,a,b,a\ncackle,b,c,cackle\n", "[cackle] syn=a,b,c,cackle\n[a]\n[b]\n[c]\n",
              "a key on two lines keeps one list with each synonym once, itself included");
        check(thesaurus, "flabby,,soft,\nalone\n,x,y\n",
              "[flabby] syn=soft\n[alone]\n[soft]\n[x]\n[y]\n",
              "empty fields are passed over, and a line with no key links nothing");
        check(thesaurus, "key,caf\xc3\xa9,ok\ncaf\xc3\xa9,a,b\n",
              "[key] syn=caf\xc3\xa9,ok\n[caf\xc3\xa9] syn=a,b\n[ok]\n[a]\n[b]\n",
              "a field outside ASCII is a word and a link");
        check_refusal(thesaurus, "key,fine\nother,ta\tb,ok\n", control_code(2),
                      "a synonym with a control code is refused");
        check_refusal(thesaurus, "key,fine\n\nde\x7fl,a,b\n", control_code(3),
                      "a key with a control code is refused");
        check_refusal(thesaurus, "key,ta\tb\nde\x7fl,a,b\n", control_code(2),
                      "a key that is refused is named ahead of a synonym on a line before it");
        check(thesaurus, "Hell,hell,Hades\n", "[Hell] syn=hell,Hades\n[hell]\n[Hades]\n",
              "spellings keep their case");
    }


    void check_parts_of_speech()
    {
        auto const pos = Import::moby_mns_part_mns_of_mns_speech::grab();
        check(pos, "about\\vP\r\nthe\\D\r\n\r\nhello\\!\r\nquux\\Nx\r\nabout\\N\r\nnone\\x\r\nlast\\A",
              "[about] pos=NPv\n[the] pos=D\n[hello] pos=n\n[quux] pos=N\n[none]\n[last] pos=A\n",
              "a word's codes on every line it has; ! is n; a code that is no part of speech adds none");
        check(pos, "Ab\x8elard\\N\r\n\\N\x8e\r\n\\N\r\nok\\Vti\r\nedge\\ ~\r\n",
              "[Ab\xc3\xa9lard] pos=N\n[ok] pos=Vit\n[edge]\n",
              "mobypos.txt is read as Mac Roman; a line with no word is no line, whatever its codes; a "
              "space and a tilde are printable codes, and no parts of speech");
        for (std::string const codes : {"N\x8e", "N\x01", "\x1fN", "N\x7f"})
            check_error(pos, "fine\\N\r\n\r\nbad\\" + codes + "\r\n",
                        "line 3 has parts of speech outside printable ASCII",
                        "codes with a letter outside ASCII or a control code stop the import");
        check_refusal(pos, "fine\\N\r\nta\tb\\N\r\n", control_code(2),
                      "a word with a control code is refused");
        check_error(pos, "fine\\N\r\noops\r\n", "line 2", "a line without a backslash");
    }


    void check_fallows()
    {
        auto const fallows = Import::fallows::grab();
        check(fallows,
              "Preface text. KEY: not at the start of a line.\r\n"
              "\r\n"
              "KEY: About.\r\n"
              "SYN: Around, nearly,\r\n"
              "approximately.\r\n"
              "ANT: Exactly.\r\n"
              "=\r\n"
              "KEY: Tail.\r\n"
              "SYN: Back_end, end, Well-known, give up. Not this.\r\n"
              "ANT: Head, the.\r\n"
              "=\r\n"
              "KEY: Tail_\\A.\\\r\n"
              "SYN: End, rear.\r\n"
              "=\r\n"
              "KEY: Bad,key.\r\n"
              "SYN: Lost.\r\n"
              "=\r\n"
              "KEY: Paris (city).\r\n"
              "ANT: Rome, 2nd, Caf\xc3\xa9.\r\n",
              "[about] syn=around,nearly,approximately ant=exactly\n"
              "[around]\n[nearly]\n[approximately]\n[exactly]\n"
              "[tail] syn=end,well-known,give,up,rear ant=head,the\n"
              "[end]\n[well-known]\n[give]\n[up]\n[head]\n[the]\n[rear]\n"
              "[paris] ant=rome\n"
              "[rome]\n",
              "keys with their lists in lower case, a word at a time up to the first period, each word "
              "of a list a word of the dataset from where it first comes; a word with a symbol is "
              "dropped, and so is a key with one, with its lists");
        check(fallows, "SYN: Orphan.\nKEY: A.\nSYN: A, b - c.\nKEY:B.\nSYN: d.\nKEY: .\nANT: e.\n",
              "[a] syn=a,b,-,c,d\n[b]\n[-]\n[c]\n[d]\n",
              "a list goes to the key above it; KEY: needs its space, and an empty key is no key");
        check(fallows, "KEY: A.\nSYN: b.\nKEY: Bad,key.\nSYN: c.\nKEY: Well-known.\nANT: obscure.\nKEY: Z",
              "[a] syn=b\n[b]\n[well-known] ant=obscure\n[obscure]\n[z]\n",
              "the lists under a dropped key go nowhere, and their words are no words of the dataset");
        check(fallows, "KEY: A.\nSYN: b, c\nANT: d.\nKEY: E.\nSYN: f.\n",
              "[a] syn=b,c,d\n[b]\n[c]\n[d]\n[e] syn=f\n[f]\n",
              "a list with no period runs on through the next line to the first period");
        check(fallows, "KEY: A.\nSYN: b.\nKEY: B.\nANT: c, a.\n", "[a] syn=b\n[b] ant=c,a\n[c]\n",
              "a word of a list that is a key further down is one word");
        check(fallows, "KEY: A.\nSYN: b, ta\tb, c.\nKEY: De\x7fl.\nSYN: d.\n", "[a] syn=b,c\n[b]\n[c]\n",
              "a control code is a symbol like any other: its word is dropped, and so is a key with one");
        check_error(fallows, "KEY: A.\nSYN: b, c\n", "period", "a list that the file ends before a period");
    }


    void check_crumbs_hints()
    {
        std::string const hints =
            "~][~Term\nPresidency\n~][~Syn\nPresidecy\n\n~][~Term\nshtroizel\nabout\n\n~][~Term\nQ\n"
            "~][~Def\nA\n_spc_\nspot\n\n~][~Term\nwar\n~][~Ant\npeace\n~][~Syn\nconflict\nconflict\n"
            "~][~Def\nfighting\n~][~Term\n_spc_\r\n~][~Syn\r\nlast";
        check(Import::crumbs_mns_hints::grab(), hints,
              "[Presidency] syn=Presidecy\n[Presidecy]\n[shtroizel]\n[about]\n[Q]\n"
              "[war] syn=conflict ant=peace\n[peace]\n[conflict]\n[ ] syn=last\n[last]\n",
              "terms with their synonyms and antonyms, each of them a word; _spc_ is a space");
        check(Import::crumbs_mns_hint_mns_definitions::grab(), hints, "[A]\n[spot]\n[fighting]\n",
              "the definition lines, but for _spc_");
        check(Import::crumbs_mns_hints::grab(), "~][~Syn\nloose\n~][~Term\nkey\n", "[loose]\n[key]\n",
              "a synonym with no term above it is a word with no link");
        check(Import::crumbs_mns_hints::grab(), "~][~Term\nfirst\n~][~Term\nsecond\n~][~Ant\nfirst\n",
              "[first]\n[second] ant=first\n", "a link to the first word of the dataset is a link");
        check(Import::crumbs_mns_hints::grab(), "~][~Term\nfirst\n~][~Term\ncaf\xc3\xa9\n~][~Syn\nbar\n",
              "[first]\n[caf\xc3\xa9] syn=bar\n[bar]\n", "a term outside ASCII is a term");
        check_refusal(Import::crumbs_mns_hints::grab(), "~][~Term\nfirst\n~][~Term\nta\tb\n~][~Syn\nbar\n",
                      control_code(4), "a term with a control code is refused");
        check_refusal(Import::crumbs_mns_hints::grab(), "~][~Term\nfirst\n~][~Ant\nfine\nde\x7fl\n",
                      control_code(5), "an antonym with a control code is refused");
        check_refusal(Import::crumbs_mns_hint_mns_definitions::grab(),
                      "~][~Term\nkey\n~][~Def\nfine\n\nta\tb\n", control_code(6),
                      "a definition line with a control code is refused");
        for (auto const & import : {Import::crumbs_mns_hints::grab(),
                                    Import::crumbs_mns_hint_mns_definitions::grab()})
        {
            check_error(import, "~][~Term\nkey\n~][~Nope\nx\n", "line 3", "a mode it doesn't know");
            check_error(import, "stray\n~][~Term\nkey\n", "line 1", "a line above the first mode");
        }
    }


    // reads the bytes as UTF-8 and expects them back unchanged, or an error that names this line
    void check_utf8(std::string const & bytes, size_t bad_line, std::string const & what)
    {
        std::string text;
        std::string error;
        bool const read = encoding::to_utf8(Encoding::Type{}, bytes, text, error);
        if (bad_line == 0)
            expect(read && text == bytes, "UTF-8: " + what + ": refused with: " + error);
        else
            expect(!read && error == "line " + std::to_string(bad_line) + " isn't UTF-8",
                   "UTF-8: " + what + ": " + (read ? "read without an error" : "got '" + error + "'"));
    }


    void check_encodings(std::filesystem::path const & fixtures)
    {
        std::string low;
        for (int byte = 0; byte < 128; ++byte)
            low += static_cast<char>(byte);
        std::string high;
        for (int byte = 128; byte < 256; ++byte)
        {
            high += static_cast<char>(byte);
            if (byte % 16 == 15)
                high += '\n';
        }

        expect(Encoding::variants_by_index().size() == 2, "the encodings are Mac Roman and code page 437");
        for (auto const & encoding : Encoding::variants_by_index())
        {
            std::string text;
            std::string error;
            expect(encoding::to_utf8(encoding, low, text, error) && text == low,
                   encoding.as_string() + ": the bytes below 128 stay as they are");
            std::string const expected = slurp(fixtures / encoding.as_string());
            text = "left over";
            expect(encoding::to_utf8(encoding, high, text, error) && !expected.empty() && text == expected,
                   encoding.as_string() + ": the bytes from 128: got\n" + text + "expected\n" + expected);
        }

        check_utf8(low, 0, "the bytes below 128");
        check_utf8("", 0, "no byte");
        check_utf8("a\xc2\x80 \xdf\xbf\n\xe0\xa0\x80 \xe1\x80\xbf \xec\xbf\x80\r\n"
                   "\xed\x9f\xbf \xee\x80\x80 \xef\xbf\xbf\r"
                   "\xf0\x90\x80\x80 \xf1\x80\xbf\x80 \xf3\xbf\x80\xbf \xf4\x8f\xbf\xbf",
                   0, "the first and the last sequence of each length and range");
        struct Bad
        {
            std::string bytes;
            std::string what;
        };
        for (auto const & bad : {
                 Bad{"\x80", "a continuation byte alone"},
                 Bad{"\xbf", "the last continuation byte alone"},
                 Bad{"\xc0\x80", "two bytes for a character of one"},
                 Bad{"\xc1\xbf", "two bytes for the last character of one"},
                 Bad{"\xc2", "two bytes cut short"},
                 Bad{"\xc2\x7f", "a second byte below the continuation bytes"},
                 Bad{"\xc2\xc0", "a second byte above the continuation bytes"},
                 Bad{"\xe0\x9f\xbf", "three bytes for a character of two"},
                 Bad{"\xe1\x80", "three bytes cut short"},
                 Bad{"\xe1\x80\x7f", "a third byte below the continuation bytes"},
                 Bad{"\xe1\x80\xc0", "a third byte above the continuation bytes"},
                 Bad{"\xe1\x7f\x80", "a second of three below the continuation bytes"},
                 Bad{"\xed\xa0\x80", "a surrogate"},
                 Bad{"\xef\xc0\x80", "a second of three above the continuation bytes"},
                 Bad{"\xf0\x8f\xbf\xbf", "four bytes for a character of three"},
                 Bad{"\xf1\x80\x80", "four bytes cut short"},
                 Bad{"\xf1\x80\x80\x7f", "a fourth byte below the continuation bytes"},
                 Bad{"\xf1\x80\x80\xc0", "a fourth byte above the continuation bytes"},
                 Bad{"\xf4\x90\x80\x80", "a character past U+10FFFF"},
                 Bad{"\xf5\x80\x80\x80", "a first byte past the four-byte ones"},
                 Bad{"\xff", "the byte 255"},
             })
        {
            check_utf8("ok\n\n" + bad.bytes + "\nok\n", 3, bad.what);
            check_utf8("ok\r\nfine " + bad.bytes, 2, bad.what + ", at the end");
            check_utf8("caf\xc3\xa9" + bad.bytes + "caf\xc3\xa9\rok", 1, bad.what + ", inside a line");
        }
    }


    void check_attributes()
    {
        Import::Type import = Import::moby_mns_word_mns_crosswords_mns_delta::grab();
        std::string const author = import.as_author();
        std::string const license = import.as_license();
        expect(dataset_attributes(import) == Attributes{
                   {"dataset", "moby-word-crosswords-delta"},
                   {"title", "Moby Word II: Official Crosswords Delta"},
                   {"author", "Grady Ward"},
                   {"source", "CRSWD-D.TXT of Project Gutenberg etext 3201"},
                   {"license", "public domain by grant from the author, January 2001"},
               },
               "a dataset's attributes: its name, then its import's title, author, source and license");

        import.set_author("");
        import.set_license("");
        expect(dataset_attributes(import) == Attributes{
                   {"dataset", "moby-word-crosswords-delta"},
                   {"title", "Moby Word II: Official Crosswords Delta"},
                   {"source", "CRSWD-D.TXT of Project Gutenberg etext 3201"},
               },
               "an attribute its import doesn't state is left out");
        import.set_author(author);
        import.set_license(license);
    }


    void check_refusals()
    {
        std::string const nul(1, '\0');
        for (std::string const & code :
             {std::string{"\t"}, nul, std::string{"\x1f"}, std::string{"\x7f"}})
        {
            dataset::Contributions contributions;
            expect(contributions.add("a" + code + "b", 7) < 0 && contributions.words().empty() &&
                       contributions.refusal() == control_code(7),
                   "a spelling with a control code, 0 to 31 or 127, is no word and is refused");
        }

        dataset::Contributions contributions;
        contributions.add("fine", 1);
        expect(contributions.add("_mns_", 2) < 0 && contributions.add("ta\tb", 3) < 0 &&
                   contributions.words().size() == 1 &&
                   contributions.refusal() ==
                       "line 2: '_mns_' can't be a word, since its variant name doesn't spell it back",
               "the first refusal is the one kept, got '" + contributions.refusal() + "'");

        dataset::Contributions unnumbered;
        expect(unnumbered.add("ta\tb") < 0 &&
                   unnumbered.refusal() == "a spelling with a control code can't be a word",
               "a refusal names no line for a spelling that came with none, got '" +
               unnumbered.refusal() + "'");
    }


    void check_saved(std::filesystem::path const & work)
    {
        dataset::Contributions contributions;
        expect(contributions.add("plain") == 0, "the first word is at position 0");
        int const amelie = contributions.add("Am\xc3\xa9lie");
        expect(amelie == 1, "a spelling outside ASCII is a word, at the next position");
        expect(contributions.add(" ~") == 2 && contributions.words().size() == 3,
               "a space and a tilde are no control codes");
        int const word = contributions.add("gaff sail");
        expect(word == 3, "a printable spelling is a word");
        expect(contributions.add("gaff sail") == word && contributions.words().size() == 4,
               "a spelling added again is the same word");
        expect(contributions.add("") < 0 && contributions.words().size() == 4 &&
                   contributions.refusal().empty(),
               "an empty spelling is no word and no refusal");
        if (word != 3)
            return;
        contributions[word].pos.set(parts_of_speech::v::grab());
        contributions[word].pos.set(parts_of_speech::N::grab());
        contributions[word].flags.set(word_flag::acronym::grab());
        contributions[word].flags.set(word_flag::name::grab());
        int const e = contributions.add("e");
        int const a_b = contributions.add("a b");
        int const c_d = contributions.add("c,d");
        int const f = c_d + 1;
        dataset::add_links(contributions[word].ant, {e});
        dataset::add_links(contributions[word].syn, {a_b, c_d, a_b});
        dataset::add_links(contributions[word].syn, {c_d, f, amelie});
        expect(contributions.words()[word].syn == std::vector<int>{a_b, c_d, f, amelie},
               "a word's links are positions, each once, in the order they came");

        std::filesystem::path const path = work / "tiny";
        Attributes const attributes{{"dataset", "tiny"}, {"source", "made up, for a test"}};
        expect(!contributions.save(path.string(), attributes) && !std::filesystem::exists(path),
               "a dataset with a link to a position it has no word at isn't saved");
        contributions[word].ant.push_back(-1);
        expect(contributions.add(" f ") == f && !contributions.save(path.string(), attributes) &&
                   !std::filesystem::exists(path),
               "nor is one with a link to a position before the first");
        contributions[word].ant.pop_back();
        expect(contributions.save(path.string(), attributes), "saving " + path.string());
        std::string const expected =
            "# matchable text 1\n"
            "attribute dataset tiny\n"
            "attribute source made up, for a test\n"
            "matchable contributions\n"
            "  names strings\n"
            "  property int8_t pos\n"
            "  property int8_t is_name\n"
            "  property int8_t is_male_name\n"
            "  property int8_t is_female_name\n"
            "  property int8_t is_place\n"
            "  property int8_t is_compound\n"
            "  property int8_t is_acronym\n"
            "  property int8_t is_phrase\n"
            "  property contributions::Type syn\n"
            "  property contributions::Type ant\n"
            "plain\n"
            "Am\xc3\xa9lie\n"
            "\\s~\n"
            "gaff sail  pos[]=0,0,0,0,1,0,0,0,0,0,0,0,0,0,1  is_name=1  is_acronym=1"
            "  syn[]=a b,c\\,d,\\sf\\s,Am\xc3\xa9lie  ant[]=e\n"
            "e\n"
            "a b\n"
            "c,d\n"
            "\\sf\\s\n";
        std::string const got = slurp(path);
        expect(got == expected, "a saved dataset: got\n" + got + "expected\n" + expected);

        matchable::MatchableMaker maker;
        std::filesystem::path const header = work / "tiny.h";
        expect(maker.load(path.string()) == matchable::load__status::success::grab() &&
                   maker.save_as(header.string(), {matchable::save__content::matchables::grab()},
                                 matchable::save__grow_mode::wrap::grab()) ==
                       matchable::save__status::success::grab(),
               "a saved dataset loads and saves as a header");
        std::string const links =
            "syn, contributions::esc_a_spc_b::grab(), contributions::esc_c_cma_d::grab(), "
            "contributions::esc__spc_f_spc_::grab(), contributions::esc_Am";
        std::string const as_header = slurp(header);
        expect(as_header.find(links) != std::string::npos &&
                   as_header.find("ant, contributions::esc_e::grab())") != std::string::npos,
               "in a header each link is a variant of contributions: got\n" + as_header);

        dataset::Contributions loaded;
        loaded.add("a word the loading replaces");
        Attributes loaded_attributes;
        std::string error{"an error the loading clears"};
        expect(loaded.load(path.string(), loaded_attributes, error) && error.empty(),
               "loading " + path.string() + ": " + error);
        expect(described(loaded) == described(contributions) && loaded_attributes == attributes &&
                   loaded.refusal().empty(),
               "a loaded dataset holds the words and attributes that were saved: got\n" +
               described(loaded));
        std::filesystem::path const again = work / "again";
        expect(loaded.save(again.string(), loaded_attributes) && slurp(again) == expected,
               "a loaded dataset saves as the file it was loaded from");

        // two names of one spelling, which only a header can hold
        for (auto const & [extra, refusal] : std::vector<std::pair<std::string, std::string>>{
                 {"e", "holds the word 'e' twice"}, {"esc_", "holds a word with no spelling"}})
        {
            std::filesystem::path const twice = work / extra / "tiny";
            std::filesystem::create_directories(twice.parent_path());
            std::ofstream{twice, std::ios::binary} << as_header << "GROW_MATCHABLE(contributions, " << extra
                                                   << ")\n";
            expect(!loaded.load(twice.string(), loaded_attributes, error) && error == refusal,
                   "a header with the variant " + extra + " more: got '" + error + "', expected '" +
                   refusal + "'");
        }
    }


    std::string const dataset_start{"# matchable text 1\nattribute dataset t\n"};
    std::string const dataset_properties{
        "matchable contributions\n"
        "  names strings\n"
        "  property int8_t pos\n"
        "  property int8_t is_name\n"
        "  property int8_t is_male_name\n"
        "  property int8_t is_female_name\n"
        "  property int8_t is_place\n"
        "  property int8_t is_compound\n"
        "  property int8_t is_acronym\n"
        "  property int8_t is_phrase\n"
        "  property contributions::Type syn\n"
        "  property contributions::Type ant\n"};
    std::string const dataset_head{dataset_start + dataset_properties};


    // the text with its first occurrence of a part taken out or replaced
    std::string with(std::string text, std::string const & part, std::string const & replacement)
    {
        size_t const at = text.find(part);
        expect(at != std::string::npos, "the dataset head has no '" + part + "'");
        return at == std::string::npos ? text : text.replace(at, part.size(), replacement);
    }


    // loads the text as the file t of a folder of its own into contributions that hold a word; the error,
    // empty when it loads
    std::string load_error(
        std::string const & folder,
        std::string const & text,
        dataset::Contributions & loaded
    )
    {
        std::filesystem::path const path = work_dir / "loaded" / folder / "t";
        std::filesystem::create_directories(path.parent_path());
        std::ofstream{path, std::ios::binary} << text;
        loaded.add("kept");
        Attributes attributes{{"kept", "too"}};
        std::string error;
        bool const ok = loaded.load(path.string(), attributes, error);
        expect(ok == error.empty(),
               folder + ": load() gave " + (ok ? "true" : "false") + " and the error '" + error + "'");
        expect(ok || (described(loaded) == "[kept]\n" && attributes == Attributes{{"kept", "too"}}),
               folder + ": contributions and attributes are as they were when a file doesn't load");
        return error;
    }


    void check_refused_file(
        std::string const & folder,
        std::string const & text,
        std::string const & refusal
    )
    {
        dataset::Contributions loaded;
        std::string const error = load_error(folder, text, loaded);
        expect(error == refusal, folder + ": got '" + error + "', expected '" + refusal + "'");
    }


    void check_loaded()
    {
        dataset::Contributions loaded;
        Attributes attributes;
        std::string error;
        expect(!loaded.load((work_dir / "loaded" / "no_file").string(), attributes, error) &&
                   error == "cannot be read",
               "a file that isn't there: got '" + error + "'");

        std::string const one_matchable = "holds other than one matchable named contributions";
        std::string const properties =
            "its properties are not a dataset's: pos, the is_ flags, syn and ant";
        std::string const pos = "'about': pos is not a 0 or a 1 for each part of speech";
        check_refused_file("no_matchable", "hello\n", one_matchable);
        check_refused_file("version", "# matchable text 9\n",
                           "is matchable text of a version this reader doesn't know");
        check_refused_file("syntax", dataset_head + "about  is_color=1\n",
                           "has a syntax error: line 15: "
                           "a value of a property the matchable doesn't declare");
        check_refused_file("word_twice", dataset_head + "about\naround\nabout  is_place=1\n",
                           "has a syntax error: line 17: "
                           "the variant about, which the matchable already has");
        check_refused_file("two_matchables", dataset_head + "about\nmatchable other\nx\n", one_matchable);
        check_refused_file("other_matchable",
                           with(with(with(dataset_head, "matchable contributions", "matchable words"),
                                     "contributions::Type", "words::Type"),
                                "contributions::Type", "words::Type") + "about\n",
                           one_matchable);
        check_refused_file("names_not_strings", with(dataset_head, "  names strings\n", "") + "about\n",
                           "the names of its words are not strings");
        check_refused_file("property_missing",
                           with(dataset_head, "  property int8_t is_phrase\n", "") + "about\n", properties);
        check_refused_file("property_more",
                           with(dataset_head, "  property contributions::Type syn\n",
                                "  property int8_t is_color\n  property contributions::Type syn\n") +
                               "about\n",
                           properties);
        check_refused_file("property_type", with(dataset_head, "int8_t pos", "int pos") + "about\n",
                           properties);
        check_refused_file("property_order",
                           with(with(dataset_head, "  property contributions::Type syn\n", ""),
                                "  property contributions::Type ant\n",
                                "  property contributions::Type ant\n"
                                "  property contributions::Type syn\n") +
                               "about\n",
                           properties);
        check_refused_file("no_dataset_attribute",
                           "# matchable text 1\nattribute title T\n" + dataset_properties + "about\n",
                           "has no dataset attribute");
        check_refused_file("other_dataset",
                           "# matchable text 1\nattribute dataset u\n" + dataset_properties + "about\n",
                           "is the dataset 'u', which is not its file's name");
        check_refused_file("control_code", dataset_head + "about\na\\tb\n",
                           "a spelling with a control code can't be a word");
        check_refused_file("pos_short", dataset_head + "about  pos[]=1,0\n", pos);
        check_refused_file("pos_long", dataset_head + "about  pos[]=0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1\n",
                           pos);
        check_refused_file("pos_value", dataset_head + "about  pos[]=0,0,0,0,0,0,0,0,0,0,0,0,0,0,2\n", pos);
        check_refused_file("pos_scalar", dataset_head + "about  pos=1\n", pos);
        check_refused_file("flag_value", dataset_head + "about  is_name=2\n",
                           "'about': is_name is not a 0 or a 1");
        check_refused_file("flag_list", dataset_head + "about  is_place[]=1\n",
                           "'about': is_place is not a 0 or a 1");
        check_refused_file("syn_scalar", dataset_head + "about  syn=around\naround\n",
                           "'about': syn is not a list");
        check_refused_file("ant_scalar", dataset_head + "around\nabout  ant=around\n",
                           "'about': ant is not a list");
        check_refused_file("link_undeclared", dataset_head + "plain\nabout  ant[]=plain,now here\n",
                           "'about': links 'now here', which the dataset doesn't declare");
        check_refused_file("link_empty", dataset_head + "about  syn[]=\n",
                           "'about': links '', which the dataset doesn't declare");

        dataset::Contributions lenient;
        error = load_error("lenient",
                           dataset_head +
                               "about  pos[]=0,0,0,0,0,0,0,0,0,0,0,0,0,0,0  is_name=0  is_place=1"
                               "  syn[]=around,around,about  ant[]=around\n"
                               "around  pos[]=1,0,0,0,0,0,0,0,0,0,0,0,0,0,1  is_phrase=1\n",
                           lenient);
        std::string const first_part = parts_of_speech::variants_by_string().front().as_string();
        std::string const last_part = parts_of_speech::variants_by_string().back().as_string();
        std::string const expected =
            "[about] place syn=around,about ant=around\n"
            "[around] pos=" + first_part + last_part + " phrase\n";
        expect(error.empty() && described(lenient) == expected,
               "zeros set nothing, a link repeated is one link, and a word may be linked above its line: "
               "got '" + error + "'\n" + described(lenient) + "expected\n" + expected);
    }


    std::string const parent_sha256(64, 'a');
    std::string const fork_start{
        "# matchable text 1\nattribute dataset t\nattribute parent p " + parent_sha256 + "\n"};


    // the dataset's properties as those of a corrections matchable
    std::string corrections_properties()
    {
        std::string text{dataset_properties};
        for (size_t at; (at = text.find("contributions")) != std::string::npos;)
            text.replace(at, std::string{"contributions"}.size(), "corrections");
        return text;
    }


    // a pos of the dataset's parts of speech, all 0s but the first
    std::string pos_of_first(char first)
    {
        std::string pos{"pos[]="};
        pos += first;
        for (size_t part = 1; part < parts_of_speech::variants_by_string().size(); ++part)
            pos += ",0";
        return pos;
    }


    // loads the text as a collection from a file t of a folder of its own, and gives the error
    std::string collection_error(
        std::string const & folder,
        std::string const & text,
        dataset::Collection & loaded
    )
    {
        std::filesystem::path const path = work_dir / "collections" / folder / "t";
        std::filesystem::create_directories(path.parent_path());
        std::ofstream{path, std::ios::binary} << text;
        loaded.parent = "kept";
        std::string error;
        bool const ok = loaded.load(path.string(), error);
        expect(ok == error.empty(),
               folder + ": load() gave " + (ok ? "true" : "false") + " and the error '" + error + "'");
        expect(ok || loaded.parent == "kept",
               folder + ": the collection is as it was when a file doesn't load");
        return error;
    }


    void check_refused_collection(
        std::string const & folder,
        std::string const & text,
        std::string const & refusal
    )
    {
        dataset::Collection loaded;
        std::string const error = collection_error(folder, text, loaded);
        expect(error == refusal, folder + ": got '" + error + "', expected '" + refusal + "'");
    }


    void check_collections()
    {
        std::string const first_part = parts_of_speech::variants_by_string().front().as_string();
        std::string const corrections{corrections_properties()};
        std::string const fork_head{fork_start + dataset_properties};

        dataset::Collection own;
        std::string error = collection_error("own", dataset_head + "about  is_name=1\n", own);
        expect(error.empty() && own.parent.empty() && own.parent_sha256.empty() &&
                   described(own.contributions) == "[about] name\n" && own.corrections.words().empty() &&
                   own.attributes == Attributes{{"dataset", "t"}},
               "a dataset of its own: got '" + error + "', parent '" + own.parent + "'\n" +
                   described(own.contributions) + described(own.corrections));

        dataset::Collection fork;
        error = collection_error("fork",
                                 fork_head + "about  is_name=1\n" + corrections +
                                     "around\nhappy  ant[]=glad  is_place=1\nglad  ant[]=happy\n"
                                     "big  " + pos_of_first('1') + "  syn[]=big\n",
                                 fork);
        std::string const removed =
            "[around]\n[happy] place ant=glad\n[glad] ant=happy\n[big] pos=" + first_part + " syn=big\n";
        expect(error.empty() && fork.parent == "p" && fork.parent_sha256 == parent_sha256 &&
                   described(fork.contributions) == "[about] name\n" &&
                   described(fork.corrections) == removed &&
                   fork.attributes == Attributes{{"dataset", "t"}, {"parent", "p " + parent_sha256}},
               "a fork: got '" + error + "', parent '" + fork.parent + " " + fork.parent_sha256 + "'\n" +
                   described(fork.contributions) + described(fork.corrections) + "expected corrections\n" +
                   removed);

        dataset::Contributions plain;
        expect(load_error("fork_as_dataset", fork_head + "about\n" + corrections + "around\n", plain) ==
                   "holds other than one matchable named contributions",
               "a fork's file is no dataset to Contributions::load()");

        auto const fork_of =
            [&](std::string const & parent)
            {
                return "# matchable text 1\nattribute dataset t\nattribute parent " + parent + "\n" +
                       dataset_properties + "about\n" + corrections + "around\n";
            };
        auto const correcting = [&](std::string const & lines) { return fork_head + corrections + lines; };
        std::string const not_sha256{"its parent attribute is not a dataset's name and a SHA-256"};
        std::string const not_both{"holds other than the matchables contributions and corrections"};
        std::string const one_way{
            "corrections, 'happy': ant lists 'glad', which doesn't list 'happy' back"};
        check_refused_collection("parent_alone", fork_of("p"), not_sha256);
        check_refused_collection("parent_short", fork_of("p " + std::string(63, 'a')), not_sha256);
        check_refused_collection("parent_upper", fork_of("p " + std::string(64, 'A')), not_sha256);
        check_refused_collection("parent_no_name", fork_of("\\s" + parent_sha256), not_sha256);
        check_refused_collection("parent_itself", fork_of("t " + parent_sha256), "is its own parent");
        check_refused_collection("corrections_alone", dataset_head + "about\n" + corrections + "around\n",
                                 "holds corrections and names no parent");
        check_refused_collection("fork_without_corrections", fork_head + "about\n", not_both);
        check_refused_collection("fork_more", correcting("around\nmatchable other\nx\n"), not_both);
        check_refused_collection("fork_other_dataset",
                                 with(fork_head, "dataset t", "dataset u") + "about\n" + corrections,
                                 "is the dataset 'u', which is not its file's name");
        check_refused_collection("corrections_names",
                                 fork_head + with(corrections, "  names strings\n", ""),
                                 "the names of its corrections are not strings");
        check_refused_collection("corrections_links",
                                 fork_head + with(corrections, "corrections::Type", "contributions::Type"),
                                 "the properties of its corrections are not a dataset's: pos, the is_ "
                                 "flags, syn and ant");
        check_refused_collection("fork_contribution", fork_head + "about  is_name=2\n" + corrections,
                                 "'about': is_name is not a 0 or a 1");
        check_refused_collection("correction_twice", correcting("about\naround\nabout\n"),
                                 "has a syntax error: line 30: the variant about, which the matchable "
                                 "already has");
        check_refused_collection("correction_undeclared", correcting("happy  ant[]=glad\n"),
                                 "corrections, 'happy': links 'glad', which the dataset doesn't declare");
        check_refused_collection("correction_flag_zero", correcting("about  is_name=0\n"),
                                 "corrections, 'about': is_name=0 removes nothing");
        check_refused_collection("correction_pos_zeros", correcting("about  " + pos_of_first('0') + "\n"),
                                 "corrections, 'about': a pos without a 1 removes nothing");
        check_refused_collection("correction_one_way", correcting("happy  ant[]=glad\nglad\n"), one_way);
        check_refused_collection("correction_other_list",
                                 correcting("glad  syn[]=happy\nhappy  ant[]=glad  syn[]=glad\n"), one_way);
    }
}



int main(int argc, char ** argv)
{
    if (argc != 3)
    {
        std::cout << "usage: importers_check <work dir> <encodings dir>" << std::endl;
        return 2;
    }
    std::filesystem::path const work{argv[1]};
    std::filesystem::remove_all(work);
    std::filesystem::create_directories(work);
    work_dir = work;

    for (auto const & import : Import::variants_by_index())
    {
        expect(nullptr != import.as_run(), import.as_string() + " has no run function");
        expect(!import.as_file().empty(), import.as_string() + " names no file");
        expect(!import.as_title().empty(), import.as_string() + " states no title");
        expect(!import.as_source().empty(), import.as_string() + " names no source");
    }

    check_word_lists();
    check_thesaurus();
    check_parts_of_speech();
    check_fallows();
    check_crumbs_hints();
    check_encodings(argv[2]);
    check_attributes();
    check_refusals();
    check_saved(work);
    check_loaded();
    check_collections();

    std::cout << (failures == 0 ? "ok" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
