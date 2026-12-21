// driver_check list
// driver_check write <folder>
// The driver's library by itself, with no interface linked: list prints the name of each file of the
// engine's source the driver carries, a line each, and write makes <folder> hold that source, printing
// what went wrong when it can't.
#include <iostream>
#include <string>

#include "engine_source.h"
#include "matchable/matchable.h"



PROPERTYx1_MATCHABLE(int, argument_count, Task, list, write)
MATCHABLE_VARIANT_PROPERTY_VALUE(Task, list, argument_count, 0)
MATCHABLE_VARIANT_PROPERTY_VALUE(Task, write, argument_count, 1)


int main(int argc, char ** argv)
{
    Task::Type const task = Task::from_string(argc > 1 ? argv[1] : "");
    if (task.is_nil() || argc != 2 + task.as_argument_count())
    {
        std::cout << "driver_check list | write <folder>" << std::endl;
        return 2;
    }

    std::string problem;
    task.match_strict({
        {Task::list::grab(), [&]() {
            for (driver::CarriedFile const & file : driver::engine_source())
                std::cout << file.name << "\n";
        }},
        {Task::write::grab(), [&]() { problem = driver::write_engine_source(argv[2]); }},
    });
    if (problem.empty())
        return 0;

    std::cout << problem << std::endl;
    return 1;
}
