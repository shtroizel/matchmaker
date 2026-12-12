#include <base.h>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <utility>

#include <matchable/MatchableMaker.h>



namespace
{
    // the marks an entry can have, each a property a base's matchable may declare
    std::vector<std::pair<std::string, std::string>> const & marks()
    {
        static std::vector<std::pair<std::string, std::string>> const declared{
            {"int8_t", "annotate_only"},
            {"int8_t", "wall"}
        };
        return declared;
    }



    // the file of the dataset of that name in a directory, empty when the directory has none
    std::filesystem::path dataset_in(std::string const & directory, std::string const & name)
    {
        if (directory.empty() || name.empty() || std::filesystem::path{name}.filename() != name)
            return {};
        std::filesystem::path const file = std::filesystem::path{directory} / name;
        return std::filesystem::is_regular_file(file) ? file : std::filesystem::path{};
    }
}



namespace base
{
    bool load(
        std::string const & path,
        std::string const & data_dir,
        std::string const & datasets_dir,
        std::string & name,
        std::vector<Entry> & entries,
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
        if (maker.matchables.size() != 1 || maker.matchables.count("base") == 0)
            return fail("holds other than one matchable named base");
        matchable::Matchable const & listed = *maker.matchables.at("base");
        if (!listed.names_are_strings)
            return fail("the names of its entries are not strings");
        for (auto const & property : listed.property_types_and_names)
            if (std::find(marks().begin(), marks().end(), property) == marks().end())
                return fail("its properties are not marks of a base: int8_t annotate_only and int8_t wall");

        auto const named = std::find_if(
            maker.attributes.begin(), maker.attributes.end(),
            [](std::pair<std::string, std::string> const & attribute)
            {
                return attribute.first == "base";
            }
        );
        if (named == maker.attributes.end() || named->second.empty())
            return fail("has no base attribute");
        if (listed.variants().empty())
            return fail("lists no dataset and no book");

        std::vector<Entry> read;
        for (auto const & variant : listed.variants())
        {
            Entry entry;
            entry.name = matchable::escapable::unescape_all(variant.variant_name);
            auto const refuse =
                [&](std::string const & why)
                {
                    return fail("'" + entry.name + "'" + why);
                };

            for (auto const & [mark, value, values] : variant.properties)
            {
                if (value != "0" && value != "1")
                    return refuse(": " + mark + " is not a 0 or a 1");
                (mark == "wall" ? entry.wall : entry.annotate_only) = value == "1";
            }

            std::filesystem::path const imported = dataset_in(datasets_dir, entry.name);
            std::filesystem::path const kept = dataset_in(data_dir, entry.name);
            if (!imported.empty() && !kept.empty())
                return refuse(" names a dataset of the datasets directory and one of the data directory");
            entry.dataset = imported.empty() ? kept : imported;
            entry.book = Buch::from_string(entry.name);
            if (entry.dataset.empty() && entry.book.is_nil())
                return refuse(" names no dataset and no book");
            if (!entry.dataset.empty() && !entry.book.is_nil())
                return refuse(" names a dataset and a book");
            for (auto const & [mark, marked] : {std::pair{"annotate_only", entry.annotate_only},
                                                std::pair{"wall", entry.wall}})
                if (marked && !entry.book.is_nil())
                    return refuse(std::string{" is a book, and "} + mark + " marks a dataset");

            read.push_back(entry);
        }

        name = named->second;
        entries = std::move(read);
        error.clear();
        return true;
    }



    std::string & name() { static std::string s; return s; }
    std::vector<Entry> & entries() { static std::vector<Entry> list; return list; }



    Entry & entry(std::string const & name)
    {
        for (auto & listed : entries())
            if (listed.name == name)
                return listed;
        std::cout << "the base lists no '" << name << "'" << std::endl;
        abort();
    }



    void read(Run const & run)
    {
        for (bool const annotating : {false, true})
        {
            for (auto const & listed : entries())
            {
                if (listed.annotate_only != annotating)
                    continue;
                if (listed.book.is_nil())
                {
                    SerialTask::reading::grab().set_dataset(listed.name);
                    run(SerialTask::reading::grab());
                    continue;
                }
                for (auto const & task : SerialTask::variants_by_index())
                {
                    if (task == SerialTask::saving_spc_matchables::grab())
                        break;
                    if (SerialTask::book_of(task) == listed.book)
                        run(task);
                }
            }
        }
    }



    void link(Run const & run)
    {
        for (auto const & listed : entries())
        {
            if (listed.kept.words().empty())
                continue;
            SerialTask::linking::grab().set_dataset(listed.name);
            run(SerialTask::linking::grab());
        }
    }
}
