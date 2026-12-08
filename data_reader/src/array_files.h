#pragma once

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>



// the files of the generated arrays, in the form the library compiles them in: text, each array's ints as
// C++ source, or binary, its ints in this machine's byte order in a file the assembler includes whole
namespace array_files
{
    enum class Form { binary, text };

    inline bool parse_form(std::string const & name, Form & form)
    {
        if (name == "binary")
            form = Form::binary;
        else if (name == "text")
            form = Form::text;
        else
            return false;
        return true;
    }

    inline char const * form_name(Form form)
    {
        return form == Form::binary ? "binary" : "text";
    }

    inline bool closed(std::ofstream & f, std::filesystem::path const & path)
    {
        f.close();
        if (!f)
        {
            std::cout << "failed to write " << path << std::endl;
            return false;
        }
        return true;
    }

    // the form the files in dir are written in, for the configure to check
    inline bool write_form(std::filesystem::path const & dir, Form form)
    {
        std::filesystem::create_directories(dir);
        std::ofstream f{dir / "form"};
        f << form_name(form) << "\n";
        return closed(f, dir / "form");
    }

    // ints as text, each followed by a comma
    inline void write_ints(std::ofstream & f, std::vector<int> const & values)
    {
        for (int value : values)
            f << value << ",\n";
    }

    // <name>.bin holds the ints, and <name>.cpp defines the array mm_arrays_<name> from it
    inline bool write_binary(std::filesystem::path const & dir, std::string const & name,
                             std::vector<int> const & values)
    {
        std::filesystem::path const bin{
            std::filesystem::absolute(dir / (name + ".bin")).lexically_normal()
        };
        if (bin.string().find_first_of("\"\\\n") != std::string::npos)
        {
            std::cout << "the assembler can't include " << bin << ", whose path holds a quote, a "
                      << "backslash or a line break: build in another directory, or with "
                      << "--array_form=text" << std::endl;
            return false;
        }
        std::ofstream b{bin, std::ios::binary};
        b.write(reinterpret_cast<char const *>(values.data()),
                (std::streamsize) (values.size() * sizeof(int)));
        if (!closed(b, bin))
            return false;

        std::filesystem::path const source{dir / (name + ".cpp")};
        std::ofstream s{source};
        s << "#include <incbin.h>\nMM_INCBIN(" << name << ", \"" << bin.string() << "\");\n";
        return closed(s, source);
    }

    // one int, such as a shift, as text in <name>.inc in either form
    inline bool write_value(std::filesystem::path const & dir, std::string const & name, int value)
    {
        std::filesystem::create_directories(dir);
        std::filesystem::path const path{dir / (name + ".inc")};
        std::ofstream f{path};
        write_ints(f, {value});
        return closed(f, path);
    }

    // an array the library compiles in whole: its ints in <name>.inc as text, or its count there and its
    // ints in <name>.bin
    inline bool write_whole(std::filesystem::path const & dir, Form form, std::string const & name,
                            std::vector<int> const & values)
    {
        std::filesystem::create_directories(dir);
        std::filesystem::path const path{dir / (name + ".inc")};
        std::ofstream f{path};
        if (form == Form::text)
            write_ints(f, values);
        else
            f << values.size() << "\n";
        return closed(f, path) && (form == Form::text || write_binary(dir, name, values));
    }

    // an array the library compiles in units: <name>.inc lists the units in order, and each unit
    // <name>_<n> is a source of its own that defines the array of ints arrays::<name>_<n>, from
    // <name>_<n>.bin in the binary form
    inline bool write_units(std::filesystem::path const & dir, Form form, std::string const & name,
                            std::vector<std::vector<int>> const & units)
    {
        std::filesystem::create_directories(dir);
        std::filesystem::path const list_path{dir / (name + ".inc")};
        std::ofstream list{list_path};
        for (size_t unit = 0; unit < units.size(); ++unit)
        {
            std::string const unit_name{name + "_" + std::to_string(unit)};
            list << "MM_UNIT(" << unit_name << ")\n";

            if (form == Form::binary)
            {
                if (!write_binary(dir, unit_name, units[unit]))
                    return false;
                continue;
            }
            std::filesystem::path const path{dir / (unit_name + ".cpp")};
            std::ofstream f{path};
            f << "namespace arrays { extern int const " << unit_name << "[]; }\n"
              << "int const arrays::" << unit_name << "[] = {\n";
            write_ints(f, units[unit]);
            f << "};\n";
            if (!closed(f, path))
                return false;
        }
        return closed(list, list_path);
    }
}
