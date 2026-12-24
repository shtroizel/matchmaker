#include "json.h"

#include <cctype>
#include <cstdlib>



namespace
{
    using driver::Json;

    // values inside values, as far as a reader follows them
    int const DEEPEST{64};


    struct Reader
    {
        std::string const & text;
        std::size_t at{0};

        void skip_space()
        {
            while (at < text.size() && std::isspace(static_cast<unsigned char>(text[at])))
                ++at;
        }

        bool take(char c)
        {
            skip_space();
            if (at >= text.size() || text[at] != c)
                return false;
            ++at;
            return true;
        }

        bool hex4(unsigned & code)
        {
            if (at + 4 > text.size())
                return false;
            char * end{nullptr};
            std::string const digits = text.substr(at, 4);
            code = static_cast<unsigned>(std::strtoul(digits.c_str(), &end, 16));
            at += 4;
            return end == digits.c_str() + 4;
        }

        static void append_utf8(std::string & out, unsigned code)
        {
            if (code < 0x80)
                out += static_cast<char>(code);
            else if (code < 0x800)
            {
                out += static_cast<char>(0xC0 | (code >> 6));
                out += static_cast<char>(0x80 | (code & 0x3F));
            }
            else if (code < 0x10000)
            {
                out += static_cast<char>(0xE0 | (code >> 12));
                out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (code & 0x3F));
            }
            else
            {
                out += static_cast<char>(0xF0 | (code >> 18));
                out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
                out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (code & 0x3F));
            }
        }

        // a string, from after its opening quote
        bool string(std::string & out)
        {
            static std::string const escapes{"\"\\/bfnrt"}, escaped{"\"\\/\b\f\n\r\t"};
            while (at < text.size() && text[at] != '"')
            {
                if (text[at] != '\\')
                {
                    out += text[at++];
                    continue;
                }
                if (++at >= text.size())
                    return false;
                char const c = text[at++];
                std::size_t const known = escapes.find(c);
                if (known != std::string::npos)
                {
                    out += escaped[known];
                    continue;
                }
                unsigned code{0};
                if (c != 'u' || !hex4(code))
                    return false;
                // a code point beyond the first 65536 is written as two escapes
                if (code >= 0xD800 && code < 0xDC00)
                {
                    unsigned low{0};
                    if (text.compare(at, 2, "\\u") != 0)
                        return false;
                    at += 2;
                    if (!hex4(low) || low < 0xDC00 || low >= 0xE000)
                        return false;
                    code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                }
                append_utf8(out, code);
            }
            return take('"');
        }

        bool value(Json & out, int depth)
        {
            if (depth > DEEPEST)
                return false;
            if (take('"'))
                return string(out.text);
            if (take('['))
            {
                if (take(']'))
                    return true;
                do
                    if (!value(out.items.emplace_back(), depth + 1))
                        return false;
                while (take(','));
                return take(']');
            }
            if (take('{'))
            {
                if (take('}'))
                    return true;
                do
                {
                    std::string name;
                    if (!take('"') || !string(name) || !take(':'))
                        return false;
                    out.members.emplace_back(name, Json{});
                    if (!value(out.members.back().second, depth + 1))
                        return false;
                }
                while (take(','));
                return take('}');
            }
            skip_space();
            std::size_t const begin = at;
            while (at < text.size() && (std::isalnum(static_cast<unsigned char>(text[at])) ||
                                        text[at] == '-' || text[at] == '+' || text[at] == '.'))
                ++at;
            out.text = text.substr(begin, at - begin);
            return at > begin;
        }
    };
}


driver::Json const & driver::Json::at(std::string const & name) const
{
    static Json const nothing;
    for (auto const & member : members)
        if (member.first == name)
            return member.second;
    return nothing;
}


bool driver::read_json(std::string const & text, Json & value)
{
    Reader reader{text};
    if (!reader.value(value, 0))
        return false;
    reader.skip_space();
    return reader.at == text.size();
}
