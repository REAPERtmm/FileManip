#pragma once

#include <cstdint>
#include <string>

namespace fm
{
    struct TextHelper
    {
        static bool IsValidUTF8(const std::string& text);

        static std::string ConvertLatin1ToUTF8(const std::string& text);

        // Lit jusqu'au premier '\0' (exclu). S'il n'y en a pas, lit les data_size octets.
        static std::string ReadNullTerminated(const uint8_t* data, uint64_t data_size);

        // Retire les '\0' en fin de chaîne
        static std::string TrimNull(std::string text);
    };
} // namespace fm
