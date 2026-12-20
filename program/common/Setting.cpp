#include "Setting.h"

#include <filesystem>
#include <system_error>
#include <tuple>

#include "matchable/MatchableMaker.h"



namespace
{
    std::string settings_file()
    {
        std::error_code ec;
        std::filesystem::path const bin = std::filesystem::read_symlink("/proc/self/exe", ec).parent_path();
        if (ec || bin.filename() != "bin")
            return {};
        return (bin.parent_path() / "settings").string();
    }
}


void load_settings()
{
    std::string const file = settings_file();
    matchable::MatchableMaker maker;
    if (file.empty() || maker.load(file) != matchable::load__status::success::grab())
        return;
    auto const found = maker.matchables.find("Setting");
    if (found == maker.matchables.end())
        return;
    for (auto const & variant : found->second->variants())
    {
        Setting::Type setting = Setting::from_string(variant.variant_name);
        if (setting.is_nil())
            continue;
        for (auto const & property : variant.properties)
        {
            std::string const & value = std::get<1>(property);
            if (std::get<0>(property) == "value" && value.size() >= 2 && value.front() == '"' &&
                    value.back() == '"')
                setting.set_value(value.substr(1, value.size() - 2));
        }
    }
}


void save_settings()
{
    std::string const file = settings_file();
    matchable::MatchableMaker maker;
    matchable::Matchable * const setting = maker.grab("Setting");
    setting->add_property("std::string", "value");
    for (Setting::Type const & s : Setting::variants())
    {
        if (s.as_value().empty())
            continue;
        setting->add_variant(s.as_string());
        // the values are variant names, which need no escapes; matchable keeps its string literals to
        // itself
        setting->set_property(s.as_string(), "value", "\"" + s.as_value() + "\"");
    }
    if (!file.empty() && !setting->variants().empty())
        maker.save_as_text(file);
}
