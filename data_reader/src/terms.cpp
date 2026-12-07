#include <terms.h>

#include <string>

#include <Stage0Data.h>



int mm_count()
{
    return Stage0Data::words().count();
}



char const * mm_at(int index, int * length)
{
    static std::string const none;
    std::string const & spelling =
        index >= 0 && index < mm_count() ? Stage0Data::words().at(index).spelling : none;
    if (nullptr != length)
        *length = static_cast<int>(spelling.size());
    return spelling.c_str();
}



int mm_lookup(char const * term, bool * found)
{
    bool is_term{false};
    int const index = Stage0Data::words().lookup(term, is_term);
    if (nullptr != found)
        *found = is_term;
    return index;
}



void mm_lookup_any_case(char const * term, int * start, int * length)
{
    Stage0Data::words().lookup_any_case(term, *start, *length);
}



int mm_ordinal_summation(int index)
{
    if (index < 0 || index >= mm_count())
        return 0;
    return Stage0Data::ordinal_summation(Stage0Data::words().at(index).spelling);
}
