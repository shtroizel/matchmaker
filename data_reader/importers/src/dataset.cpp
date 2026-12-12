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



    // the properties of the contributions matchable, each a type and a name
    std::vector<std::pair<std::string, std::string>> properties()
    {
        std::vector<std::pair<std::string, std::string>> declared{{"int8_t", "pos"}};
        for (auto const & flag : word_flag::variants_by_index())
            declared.emplace_back("int8_t", "is_" + flag.as_string());
        declared.emplace_back("contributions::Type", "syn");
        declared.emplace_back("contributions::Type", "ant");
        return declared;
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
        for (auto const & [type, name] : properties())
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
        auto const fail =
            [&error](std::string const & why)
            {
                error = why;
                return false;
            };

        matchable::MatchableMaker maker;
        std::string reason;
        matchable::load__status::Type const status = maker.load(path, reason);
        if (status == matchable::load__status::io_error::grab())
            return fail("cannot be read");
        if (status == matchable::load__status::unsupported_version::grab())
            return fail("is matchable text of a version this reader doesn't know");
        if (status != matchable::load__status::success::grab())
            return fail("has a syntax error: " + reason);
        if (maker.matchables.size() != 1 || maker.matchables.count("contributions") == 0)
            return fail("holds other than one matchable named contributions");
        matchable::Matchable const & words = *maker.matchables.at("contributions");
        if (!words.names_are_strings)
            return fail("the names of its words are not strings");
        if (words.property_types_and_names != properties())
            return fail("its properties are not a dataset's: pos, the is_ flags, syn and ant");

        auto const named = std::find_if(
            maker.attributes.begin(), maker.attributes.end(),
            [](std::pair<std::string, std::string> const & attribute)
            {
                return attribute.first == "dataset";
            }
        );
        if (named == maker.attributes.end())
            return fail("has no dataset attribute");
        if (named->second != std::filesystem::path{path}.filename().string())
            return fail("is the dataset '" + named->second + "', which is not its file's name");

        Contributions loaded;
        std::unordered_map<std::string, int> positions_by_name;
        for (auto const & variant : words.variants())
        {
            std::string const spelling = matchable::escapable::unescape_all(variant.variant_name);
            int const next = static_cast<int>(loaded.word_list.size());
            int const position = loaded.add(spelling);
            if (position < 0)
                return fail(spelling.empty() ? "holds a word with no spelling" : loaded.first_refusal);
            if (position != next)
                return fail("holds the word '" + spelling + "' twice");
            positions_by_name.emplace(variant.variant_name, position);
        }

        std::vector<parts_of_speech::Type> const & parts = parts_of_speech::variants_by_string();
        int position{0};
        for (auto const & variant : words.variants())
        {
            Word & word = loaded.word_list[position++];
            auto const refuse =
                [&](std::string const & why)
                {
                    return fail("'" + word.spelling + "': " + why);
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
                    add_links(property == "syn" ? word.syn : word.ant, targets);
                }
                else
                {
                    if (value != "0" && value != "1")
                        return refuse(property + " is not a 0 or a 1");
                    if (value == "1")
                        word.flags.set(word_flag::from_string(property.substr(3)));
                }
            }
        }

        *this = std::move(loaded);
        attributes = maker.attributes;
        error.clear();
        return true;
    }
}
