#include <encoding.h>

#include <array>
#include <cstddef>

#include <Lines.h>



namespace
{
    // the characters of the bytes 128 to 255, as the Unicode Consortium's ROMAN.TXT and CP437.TXT give them
    using High = std::array<char16_t, 128>;

    High const mac_roman{
        0x00C4, 0x00C5, 0x00C7, 0x00C9, 0x00D1, 0x00D6, 0x00DC, 0x00E1,
        0x00E0, 0x00E2, 0x00E4, 0x00E3, 0x00E5, 0x00E7, 0x00E9, 0x00E8,
        0x00EA, 0x00EB, 0x00ED, 0x00EC, 0x00EE, 0x00EF, 0x00F1, 0x00F3,
        0x00F2, 0x00F4, 0x00F6, 0x00F5, 0x00FA, 0x00F9, 0x00FB, 0x00FC,
        0x2020, 0x00B0, 0x00A2, 0x00A3, 0x00A7, 0x2022, 0x00B6, 0x00DF,
        0x00AE, 0x00A9, 0x2122, 0x00B4, 0x00A8, 0x2260, 0x00C6, 0x00D8,
        0x221E, 0x00B1, 0x2264, 0x2265, 0x00A5, 0x00B5, 0x2202, 0x2211,
        0x220F, 0x03C0, 0x222B, 0x00AA, 0x00BA, 0x03A9, 0x00E6, 0x00F8,
        0x00BF, 0x00A1, 0x00AC, 0x221A, 0x0192, 0x2248, 0x2206, 0x00AB,
        0x00BB, 0x2026, 0x00A0, 0x00C0, 0x00C3, 0x00D5, 0x0152, 0x0153,
        0x2013, 0x2014, 0x201C, 0x201D, 0x2018, 0x2019, 0x00F7, 0x25CA,
        0x00FF, 0x0178, 0x2044, 0x20AC, 0x2039, 0x203A, 0xFB01, 0xFB02,
        0x2021, 0x00B7, 0x201A, 0x201E, 0x2030, 0x00C2, 0x00CA, 0x00C1,
        0x00CB, 0x00C8, 0x00CD, 0x00CE, 0x00CF, 0x00CC, 0x00D3, 0x00D4,
        0xF8FF, 0x00D2, 0x00DA, 0x00DB, 0x00D9, 0x0131, 0x02C6, 0x02DC,
        0x00AF, 0x02D8, 0x02D9, 0x02DA, 0x00B8, 0x02DD, 0x02DB, 0x02C7,
    };

    High const code_page_437{
        0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7,
        0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
        0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9,
        0x00FF, 0x00D6, 0x00DC, 0x00A2, 0x00A3, 0x00A5, 0x20A7, 0x0192,
        0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA,
        0x00BF, 0x2310, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
        0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556,
        0x2555, 0x2563, 0x2551, 0x2557, 0x255D, 0x255C, 0x255B, 0x2510,
        0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x255E, 0x255F,
        0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x2567,
        0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256B,
        0x256A, 0x2518, 0x250C, 0x2588, 0x2584, 0x258C, 0x2590, 0x2580,
        0x03B1, 0x00DF, 0x0393, 0x03C0, 0x03A3, 0x03C3, 0x00B5, 0x03C4,
        0x03A6, 0x0398, 0x03A9, 0x03B4, 0x221E, 0x03C6, 0x03B5, 0x2229,
        0x2261, 0x00B1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00F7, 0x2248,
        0x00B0, 0x2219, 0x00B7, 0x221A, 0x207F, 0x00B2, 0x25A0, 0x00A0,
    };


    // appends a character from U+0080 on as its two or three bytes
    void append(std::string & text, char16_t const character)
    {
        if (character < 0x800)
        {
            text += static_cast<char>(0xC0 | (character >> 6));
        }
        else
        {
            text += static_cast<char>(0xE0 | (character >> 12));
            text += static_cast<char>(0x80 | ((character >> 6) & 0x3F));
        }
        text += static_cast<char>(0x80 | (character & 0x3F));
    }


    // the number of bytes of the character that starts at the position, 0 where no character of UTF-8
    // starts: the shortest form only, no surrogate and nothing past U+10FFFF
    size_t character_length(std::string const & line, size_t const position)
    {
        unsigned char const first = line[position];
        if (first < 0x80)
            return 1;

        size_t length{0};
        unsigned char second_from{0x80};
        unsigned char second_to{0xBF};
        if (first >= 0xC2 && first <= 0xDF)
        {
            length = 2;
        }
        else if (first >= 0xE0 && first <= 0xEF)
        {
            length = 3;
            if (first == 0xE0)
                second_from = 0xA0;
            if (first == 0xED)
                second_to = 0x9F;
        }
        else if (first >= 0xF0 && first <= 0xF4)
        {
            length = 4;
            if (first == 0xF0)
                second_from = 0x90;
            if (first == 0xF4)
                second_to = 0x8F;
        }
        if (position + length > line.size())
            return 0;

        for (size_t i = 1; i < length; ++i)
        {
            unsigned char const byte = line[position + i];
            if (byte < (i == 1 ? second_from : 0x80) || byte > (i == 1 ? second_to : 0xBF))
                return 0;
        }
        return length;
    }
}



namespace encoding
{
    bool to_utf8(
        Encoding::Type encoding,
        std::string const & bytes,
        std::string & text,
        std::string & error
    )
    {
        if (encoding.is_nil())
        {
            Lines lines{bytes};
            std::string line;
            size_t number{0};
            while (lines.next(line, number))
            {
                for (size_t position = 0; position < line.size();)
                {
                    size_t const length = character_length(line, position);
                    if (length == 0)
                    {
                        error = "line " + std::to_string(number) + " isn't UTF-8";
                        return false;
                    }
                    position += length;
                }
            }
            text = bytes;
            return true;
        }

        High const & high = encoding == Encoding::mac_mns_roman::grab() ? mac_roman : code_page_437;
        text.clear();
        text.reserve(bytes.size());
        for (unsigned char const byte : bytes)
        {
            if (byte < 0x80)
                text += static_cast<char>(byte);
            else
                append(text, high[byte - 0x80]);
        }
        return true;
    }
}
