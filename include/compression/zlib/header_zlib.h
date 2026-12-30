#pragma once

#include <array>
#include <cstdint>
#include <span>

#include <file/file_error.h>

namespace fm
{
    // En-tête de 2 octets d'un flux ZLIB (RFC 1950)
    struct Header_ZLIB
    {
        static constexpr uint64_t BYTE_SIZE         = 2;
        static constexpr uint8_t METHOD_DEFLATE     = 8;
        static constexpr uint8_t MAX_WINDOW_SIZE_ID = 7;

        uint8_t windowSizeId = MAX_WINDOW_SIZE_ID; // fenêtre LZ77 = 2^(windowSizeId + 8) octets, soit 32 Ko au maximum
        uint8_t level        = 0;                  // de 0 (rapide) à 3 (compression maximale), indicatif
        bool hasDictionary   = false;

        EFileError Read(std::span<const uint8_t> input);

        [[nodiscard]] std::array<uint8_t, BYTE_SIZE> Write() const;
    };
} // namespace fm
