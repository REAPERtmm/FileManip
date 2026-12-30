#include <helper/text_helper.h>

#include <algorithm>

namespace fm
{
    bool TextHelper::IsValidUTF8(const std::string& text)
    {
        uint64_t i = 0;
        while (i < text.size())
        {
            const uint8_t lead = static_cast<uint8_t>(text[i]);
            uint64_t extra     = 0;
            uint32_t min_value = 0;
            uint32_t value     = 0;

            if (lead < 0x80)
            {
                i++;
                continue;
            }
            if ((lead & 0xE0) == 0xC0)
            {
                extra     = 1;
                min_value = 0x80;
                value     = lead & 0x1F;
            }
            else if ((lead & 0xF0) == 0xE0)
            {
                extra     = 2;
                min_value = 0x800;
                value     = lead & 0x0F;
            }
            else if ((lead & 0xF8) == 0xF0)
            {
                extra     = 3;
                min_value = 0x10000;
                value     = lead & 0x07;
            }
            else
            {
                return false;
            }

            if (i + extra >= text.size())
                return false;
            for (uint64_t j = 1; j <= extra; ++j)
            {
                const uint8_t next = static_cast<uint8_t>(text[i + j]);
                if ((next & 0xC0) != 0x80)
                    return false;
                value = value << 6 | (next & 0x3F);
            }

            // forme trop longue, surrogate UTF-16 ou hors Unicode
            if (value < min_value || (0xD800 <= value && value <= 0xDFFF) || value > 0x10FFFF)
                return false;
            i += extra + 1;
        }
        return true;
    }

    std::string TextHelper::ConvertLatin1ToUTF8(const std::string& text)
    {
        std::string output;
        output.reserve(text.size());
        for (const char c : text)
        {
            const uint8_t byte = static_cast<uint8_t>(c);
            if (byte < 0x80)
            {
                output.push_back(c);
            }
            else
            {
                output.push_back(static_cast<char>(0xC0 | byte >> 6));
                output.push_back(static_cast<char>(0x80 | (byte & 0x3F)));
            }
        }
        return output;
    }

    std::string TextHelper::ReadNullTerminated(const uint8_t* data, uint64_t data_size)
    {
        return std::string(data, std::find(data, data + data_size, uint8_t{ 0 }));
    }

    std::string TextHelper::TrimNull(std::string text)
    {
        while (text.empty() == false && text.back() == '\0')
            text.pop_back();
        return text;
    }
} // namespace fm
