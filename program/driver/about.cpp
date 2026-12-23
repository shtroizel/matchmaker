#include "about.h"

#include <ctime>
#include <system_error>
#include <vector>

#include <sha256.h>

#include "matchable/MatchableMaker.h"
#include "matchable/matchable.h"

#ifndef MM_ENGINE_VERSION
    #define MM_ENGINE_VERSION ""
#endif
#ifndef MM_ENGINE_COMMIT
    #define MM_ENGINE_COMMIT ""
#endif



std::string driver::write_about(
    std::filesystem::path const & about,
    std::filesystem::path const & kept_basespec,
    std::filesystem::path const & datasets,
    std::vector<std::pair<std::string, std::string>> const & said
)
{
    matchable::MatchableMaker maker;
    std::string error;
    if (maker.load(kept_basespec.string(), error) != matchable::load__status::success::grab())
        return kept_basespec.string() + " doesn't load as a basespec: " + error;
    auto const listed = maker.matchables.find("basespec");
    if (listed == maker.matchables.end())
        return kept_basespec.string() + " holds no matchable named basespec";
    matchable::Matchable & basespec = *listed->second;

    std::vector<std::string> entries;
    for (matchable::MatchableVariant const & entry : basespec.variants())
        entries.push_back(entry.variant_name);
    basespec.add_property("std::string", "sha256");
    for (std::string const & entry : entries)
    {
        std::filesystem::path const dataset = datasets / matchable::escapable::unescape_all(entry);
        std::error_code ec;
        if (!std::filesystem::is_regular_file(dataset, ec))
            continue;
        std::string const sha256 = sha256::of_file(dataset.string());
        if (sha256.empty())
            return "the dataset " + dataset.string() + " can't be read";
        basespec.set_property(entry, "sha256", "\"" + sha256 + "\"");
    }

    maker.attributes.push_back({"engine_version", MM_ENGINE_VERSION});
    if (!std::string{MM_ENGINE_COMMIT}.empty())
        maker.attributes.push_back({"engine_commit", MM_ENGINE_COMMIT});
    maker.attributes.insert(maker.attributes.end(), said.begin(), said.end());
    std::time_t const now = std::time(nullptr);
    std::tm utc{};
    gmtime_r(&now, &utc);
    char baked[sizeof "2026-12-21T18:03:11Z"];
    std::strftime(baked, sizeof baked, "%Y-%m-%dT%H:%M:%SZ", &utc);
    maker.attributes.push_back({"baked", baked});

    if (maker.save_as_text(about.string()) != matchable::save__status::success::grab())
        return about.string() + " can't be written";
    return {};
}
