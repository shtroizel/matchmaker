#include <dataset.h>

#include <algorithm>
#include <unordered_set>

#include <matchable/MatchableMaker.h>



namespace dataset
{
    bool printable(std::string const & text)
    {
        for (unsigned char const byte : text)
            if (byte < 32 || byte > 126)
                return false;
        return true;
    }



    bool visible(std::string const & spelling)
    {
        for (unsigned char const byte : spelling)
            if (byte < 32 || byte == 127)
                return false;
        return !spelling.empty();
    }



    void add_links(std::vector<std::string> & list, std::vector<std::string> const & targets)
    {
        std::unordered_set<std::string> listed{list.begin(), list.end()};
        for (auto const & target : targets)
            if (listed.insert(target).second)
                list.push_back(target);
    }



    Word * Contributions::add(std::string const & spelling)
    {
        auto const found = positions.find(spelling);
        if (found != positions.end())
            return &word_list[found->second];

        if (!visible(spelling))
        {
            if (!spelling.empty())
                ++skipped_count;
            return nullptr;
        }

        std::string const name = "esc_" + matchable::escapable::escape_all(spelling);
        if (matchable::escapable::unescape_all(name) != spelling)
        {
            if (refused_spelling.empty())
                refused_spelling = spelling;
            return nullptr;
        }

        positions.emplace(spelling, word_list.size());
        word_list.emplace_back();
        word_list.back().spelling = spelling;
        return &word_list.back();
    }



    void Contributions::skip()
    {
        ++skipped_count;
    }



    std::deque<Word> const & Contributions::words() const
    {
        return word_list;
    }



    size_t Contributions::skipped() const
    {
        return skipped_count;
    }



    std::string const & Contributions::refused() const
    {
        return refused_spelling;
    }



    bool Contributions::save(
        std::string const & path,
        std::vector<std::pair<std::string, std::string>> const & attributes
    ) const
    {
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
        for (auto const & word : word_list)
        {
            matchable::MatchableVariant variant;
            variant.variant_name = "esc_" + matchable::escapable::escape_all(word.spelling);

            std::vector<std::string> pos;
            for (auto const & part : parts_of_speech::variants_by_string())
                pos.push_back(word.pos.is_set(part) ? "1" : "0");
            if (std::find(pos.begin(), pos.end(), "1") != pos.end())
                variant.properties.emplace_back("pos", "", pos);
            for (auto const & flag : word_flag::variants_by_index())
                if (word.flags.is_set(flag))
                    variant.properties.emplace_back("is_" + flag.as_string(), "1", no_values);
            if (!word.syn.empty())
                variant.properties.emplace_back("syn", "", word.syn);
            if (!word.ant.empty())
                variant.properties.emplace_back("ant", "", word.ant);

            contributions->add_variant(variant);
        }

        return maker.save_as_text(path) == matchable::save__status::success::grab();
    }
}
