// arrays_fixture <dir> <binary | text> <whole arrays> -- <arrays in units> -- <shifts>
// Writes <dir>/arrays as the stage 1 reader writes its arrays in the form given: each array written whole,
// each array in units (one unit each) and each shift holds one int that no other holds, counting up from
// 1 in the order named. <dir>/arrays_expected.inc then lists what each must hold, for arrays_check.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include <array_files.h>



int main(int argc, char ** argv)
{
    array_files::Form form{};
    if (argc < 3 || !array_files::parse_form(argv[2], form))
    {
        std::cout << "usage: arrays_fixture <dir> <binary | text> <whole arrays> -- <arrays in units> -- "
                  << "<shifts>" << std::endl;
        return 2;
    }

    std::filesystem::path const dir{argv[1]};
    std::filesystem::remove_all(dir / "arrays");
    std::filesystem::create_directories(dir / "arrays");
    std::ofstream expected{dir / "arrays_expected.inc"};
    int part{0};
    int value{0};
    for (int arg = 3; arg < argc; ++arg)
    {
        std::string const name{argv[arg]};
        if (name == "--")
        {
            ++part;
            continue;
        }
        ++value;
        bool written{false};
        if (part == 0)
        {
            written = array_files::write_whole(dir / "arrays", form, name, {value});
            expected << "WHOLE(" << name << ", " << value << ")\n";
        }
        else if (part == 1)
        {
            written = array_files::write_units(dir / "arrays", form, name, {{value}});
            expected << "UNITS(" << name << ", " << value << ")\n";
        }
        else
        {
            written = array_files::write_value(dir / "arrays", name, value);
            expected << "SHIFT(" << name << ", " << value << ")\n";
        }
        if (!written)
            return 1;
    }
    expected.close();
    return expected ? 0 : 1;
}
