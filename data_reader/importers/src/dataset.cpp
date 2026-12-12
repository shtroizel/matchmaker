#include <dataset.h>

#include <algorithm>
#include <filesystem>
#include <unordered_set>

#include <matchable/MatchableMaker.h>



namespace
{
    bool has_control_code(std::string const & spelling)
    {
        for (unsigned char const byte : spelling)
            if (byte < 32 || byte == 127)
                return true;
        return false;
    }



    std::string name_of(std::string const & spelling)
    {
        return "esc_" + matchable::escapable::escape_all(spelling);
    }



    using Attributes = std::vector<std::pair<std::string, std::string>>;



    // the properties of a matchable of a dataset's file, each a type and a name, its links naming its own
    // words
    std::vector<std::pair<std::string, std::string>> properties(std::string const & matchable)
    {
        std::vector<std::pair<std::string, std::string>> declared{{"int8_t", "pos"}};
        for (auto const & flag : word_flag::variants_by_index())
            declared.emplace_back("int8_t", "is_" + flag.as_string());
        declared.emplace_back(matchable + "::Type", "syn");
        declared.emplace_back(matchable + "::Type", "ant");
        return declared;
    }



    bool fail(std::string & error, std::string const & why)
    {
        error = why;
        return false;
    }



    // the value of the attribute of that key, or nullptr
    std::string const * attribute(Attributes const & attributes, std::string const & key)
    {
        auto const found = std::find_if(
            attributes.begin(), attributes.end(),
            [&key](std::pair<std::string, std::string> const & attribute) { return attribute.first == key; }
        );
        return found == attributes.end() ? nullptr : &found->second;
    }



    bool loaded(std::string const & path, matchable::MatchableMaker & maker, std::string & error)
    {
        std::string reason;
        matchable::load__status::Type const status = maker.load(path, reason);
        if (status == matchable::load__status::io_error::grab())
            return fail(error, "cannot be read");
        if (status == matchable::load__status::unsupported_version::grab())
            return fail(error, "is matchable text of a version this reader doesn't know");
        if (status != matchable::load__status::success::grab())
            return fail(error, "has a syntax error: " + reason);
        return true;
    }



    // whether the file holds the matchables of those names and no other, each with strings for names and
    // the properties of a dataset
    bool holds(matchable::MatchableMaker const & maker, std::vector<std::string> const & names,
               std::string & error)
    {
        auto const absent =
            [&maker](std::string const & name) { return maker.matchables.count(name) == 0; };
        if (maker.matchables.size() != names.size() || std::any_of(names.begin(), names.end(), absent))
            return fail(error, names.size() == 1 ?
                                   "holds other than one matchable named contributions" :
                                   "holds other than the matchables contributions and corrections");
        for (auto const & name : names)
        {
            bool const corrections = name == "corrections";
            matchable::Matchable const & words = *maker.matchables.at(name);
            if (!words.names_are_strings)
                return fail(error, corrections ? "the names of its corrections are not strings" :
                                                 "the names of its words are not strings");
            if (words.property_types_and_names != properties(name))
                return fail(error, (corrections ? "the properties of its corrections" : "its properties") +
                                   std::string{" are not a dataset's: pos, the is_ flags, syn and ant"});
        }
        return true;
    }



    // whether the file has the name its dataset attribute states
    bool named_for(std::string const & path, Attributes const & attributes, std::string & error)
    {
        std::string const * const named = attribute(attributes, "dataset");
        if (named == nullptr)
            return fail(error, "has no dataset attribute");
        if (*named != std::filesystem::path{path}.filename().string())
            return fail(error, "is the dataset '" + *named + "', which is not its file's name");
        return true;
    }



    // Reads the words of a matchable of a dataset's file with their values into contributions, the words
    // first, so a link may name a word of a later line; false with the reason for a word or a value a
    // dataset can't hold. A correction's values name what they remove: its flags are 1s, its pos holds a
    // 1, and it lists a link from both of its words
    bool read_words(matchable::Matchable const & words, bool correcting, dataset::Contributions & into,
                    std::string & error)
    {
        std::string const of{correcting ? "corrections, " : ""};
        dataset::Contributions read;
        std::unordered_map<std::string, int> positions_by_name;
        for (auto const & variant : words.variants())
        {
            std::string const spelling = matchable::escapable::unescape_all(variant.variant_name);
            int const next = static_cast<int>(read.words().size());
            int const position = read.add(spelling);
            if (position < 0)
                return fail(error,
                            of + (spelling.empty() ? "holds a word with no spelling" : read.refusal()));
            if (position != next)
                return fail(error, of + "holds the word '" + spelling + "' twice");
            positions_by_name.emplace(variant.variant_name, position);
        }

        std::vector<parts_of_speech::Type> const & parts = parts_of_speech::variants_by_string();
        int position{0};
        for (auto const & variant : words.variants())
        {
            dataset::Word & word = read[position++];
            auto const refuse =
                [&](std::string const & why)
                {
                    return fail(error, of + "'" + word.spelling + "': " + why);
                };
            for (auto const & [property, value, values] : variant.properties)
            {
                if (property == "pos")
                {
                    if (values.size() != parts.size())
                        return refuse("pos is not a 0 or a 1 for each part of speech");
                    for (size_t part = 0; part < parts.size(); ++part)
                    {
                        if (values[part] == "1")
                            word.pos.set(parts[part]);
                        else if (values[part] != "0")
                            return refuse("pos is not a 0 or a 1 for each part of speech");
                    }
                    if (correcting && word.pos.currently_set().empty())
                        return refuse("a pos without a 1 removes nothing");
                }
                else if (property == "syn" || property == "ant")
                {
                    if (!value.empty())
                        return refuse(property + " is not a list");
                    std::vector<int> targets;
                    for (auto const & name : values)
                    {
                        auto const found = positions_by_name.find(name);
                        if (found == positions_by_name.end())
                            return refuse("links '" + matchable::escapable::unescape_all(name) +
                                          "', which the dataset doesn't declare");
                        targets.push_back(found->second);
                    }
                    dataset::add_links(property == "syn" ? word.syn : word.ant, targets);
                }
                else
                {
                    if (value != "0" && value != "1")
                        return refuse(property + " is not a 0 or a 1");
                    if (correcting && value == "0")
                        return refuse(property + "=0 removes nothing");
                    if (value == "1")
                        word.flags.set(word_flag::from_string(property.substr(3)));
                }
            }
        }

        int const count = correcting ? static_cast<int>(read.words().size()) : 0;
        for (int i = 0; i < count; ++i)
        {
            dataset::Word const & word = read[i];
            for (bool const synonyms : {true, false})
            {
                for (int const target : synonyms ? word.syn : word.ant)
                {
                    std::vector<int> const & back = synonyms ? read[target].syn : read[target].ant;
                    if (std::find(back.begin(), back.end(), i) == back.end())
                        return fail(error, of + "'" + word.spelling + "': " + (synonyms ? "syn" : "ant") +
                                           " lists '" + read[target].spelling + "', which doesn't list '" +
                                           word.spelling + "' back");
                }
            }
        }

        into = std::move(read);
        return true;
    }
}



namespace dataset
{
    bool printable(std::string const & text)
    {
        for (unsigned char const byte : text)
            if (byte < 32 || byte > 126)
                return false;
        return true;
    }



    void add_links(std::vector<int> & list, std::vector<int> const & targets)
    {
        std::unordered_set<int> listed{list.begin(), list.end()};
        for (int const target : targets)
            if (listed.insert(target).second)
                list.push_back(target);
    }



    int Contributions::add(std::string const & spelling, size_t line)
    {
        auto const found = positions.find(spelling);
        if (found != positions.end())
            return found->second;
        if (spelling.empty())
            return -1;

        std::string const name = name_of(spelling);
        std::string reason;
        if (has_control_code(spelling))
            reason = "a spelling with a control code can't be a word";
        else if (matchable::escapable::unescape_all(name) != spelling)
            reason = "'" + spelling + "' can't be a word, since its variant name doesn't spell it back";
        if (!reason.empty())
        {
            if (first_refusal.empty())
                first_refusal = (line == 0 ? "" : "line " + std::to_string(line) + ": ") + reason;
            return -1;
        }

        int const position = static_cast<int>(word_list.size());
        positions.emplace(spelling, position);
        word_list.emplace_back();
        word_list.back().spelling = spelling;
        return position;
    }



    int Contributions::position(std::string const & spelling) const
    {
        auto const found = positions.find(spelling);
        return found == positions.end() ? -1 : found->second;
    }



    Word & Contributions::operator[](int position)
    {
        return word_list[position];
    }



    std::deque<Word> const & Contributions::words() const
    {
        return word_list;
    }



    std::string const & Contributions::refusal() const
    {
        return first_refusal;
    }



    bool Contributions::save(
        std::string const & path,
        std::vector<std::pair<std::string, std::string>> const & attributes
    ) const
    {
        int const count = static_cast<int>(word_list.size());
        std::vector<std::string> names;
        names.reserve(word_list.size());
        for (auto const & word : word_list)
        {
            for (auto const * links : {&word.syn, &word.ant})
                for (int const link : *links)
                    if (link < 0 || link >= count)
                        return false;
            names.push_back(name_of(word.spelling));
        }
        auto const names_of =
            [&names](std::vector<int> const & links)
            {
                std::vector<std::string> linked;
                linked.reserve(links.size());
                for (int const link : links)
                    linked.push_back(names[link]);
                return linked;
            };

        matchable::MatchableMaker maker;
        maker.attributes = attributes;
        matchable::Matchable * contributions = maker.grab("contributions");
        contributions->names_are_strings = true;
        for (auto const & [type, name] : properties("contributions"))
            contributions->add_property(type, name);

        std::vector<std::string> const no_values;
        for (int i = 0; i < count; ++i)
        {
            Word const & word = word_list[i];
            matchable::MatchableVariant variant;
            variant.variant_name = names[i];

            std::vector<std::string> pos;
            for (auto const & part : parts_of_speech::variants_by_string())
                pos.push_back(word.pos.is_set(part) ? "1" : "0");
            if (std::find(pos.begin(), pos.end(), "1") != pos.end())
                variant.properties.emplace_back("pos", "", pos);
            for (auto const & flag : word_flag::variants_by_index())
                if (word.flags.is_set(flag))
                    variant.properties.emplace_back("is_" + flag.as_string(), "1", no_values);
            if (!word.syn.empty())
                variant.properties.emplace_back("syn", "", names_of(word.syn));
            if (!word.ant.empty())
                variant.properties.emplace_back("ant", "", names_of(word.ant));

            contributions->add_variant(variant);
        }

        return maker.save_as_text(path) == matchable::save__status::success::grab();
    }



    bool Contributions::load(
        std::string const & path,
        std::vector<std::pair<std::string, std::string>> & attributes,
        std::string & error
    )
    {
        matchable::MatchableMaker maker;
        if (!loaded(path, maker, error) || !holds(maker, {"contributions"}, error) ||
                !named_for(path, maker.attributes, error))
            return false;
        Contributions read;
        if (!read_words(*maker.matchables.at("contributions"), false, read, error))
            return false;

        *this = std::move(read);
        attributes = maker.attributes;
        error.clear();
        return true;
    }



    bool Collection::load(std::string const & path, std::string & error)
    {
        matchable::MatchableMaker maker;
        if (!loaded(path, maker, error))
            return false;
        std::string const * const parent_line = attribute(maker.attributes, "parent");
        Collection read;
        if (parent_line != nullptr)
        {
            size_t const space = parent_line->find(' ');
            read.parent = parent_line->substr(0, space);
            read.parent_sha256 = space == std::string::npos ? "" : parent_line->substr(space + 1);
            bool const hex = read.parent_sha256.size() == 64 &&
                    read.parent_sha256.find_first_not_of("0123456789abcdef") == std::string::npos;
            if (read.parent.empty() || !hex)
                return fail(error, "its parent attribute is not a dataset's name and a SHA-256");
        }
        else if (maker.matchables.count("corrections") != 0)
        {
            return fail(error, "holds corrections and names no parent");
        }
        if (!holds(maker, parent_line == nullptr ? std::vector<std::string>{"contributions"} :
                                                   std::vector<std::string>{"contributions", "corrections"},
                   error) ||
                !named_for(path, maker.attributes, error))
            return false;
        if (read.parent == *attribute(maker.attributes, "dataset"))
            return fail(error, "is its own parent");
        if (!read_words(*maker.matchables.at("contributions"), false, read.contributions, error))
            return false;
        if (parent_line != nullptr &&
                !read_words(*maker.matchables.at("corrections"), true, read.corrections, error))
            return false;

        read.attributes = maker.attributes;
        *this = std::move(read);
        error.clear();
        return true;
    }
}
