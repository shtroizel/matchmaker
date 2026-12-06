#include <dataset.h>

#include <algorithm>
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
        contributions->add_property("int8_t", "pos");
        for (auto const & flag : word_flag::variants_by_index())
            contributions->add_property("int8_t", "is_" + flag.as_string());
        contributions->add_property("contributions::Type", "syn");
        contributions->add_property("contributions::Type", "ant");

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
}
