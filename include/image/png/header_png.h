#pragma once

#include <array>
#include <cstdint>

#include <file/stream/base_file.h>

namespace fm
{
    constexpr std::array<uint8_t, 8> PNG_SIGNATURE = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };

    enum class EColorType_PNG : uint8_t
    {
        GRAYSCALE        = 0,
        TRUE_COLOR       = 2,
        INDEXED          = 3,
        GRAYSCALE_ALPHA  = 4,
        TRUE_COLOR_ALPHA = 6,
    };

    struct Chunk_IHDR
    {
        uint32_t width           = 0;
        uint32_t height          = 0;
        uint8_t bitDepth         = 0;
        EColorType_PNG colorType = EColorType_PNG::GRAYSCALE;
        uint8_t compression      = 0;
        uint8_t filterMethod     = 0;
        uint8_t interlace        = 0;

        bool Read(const uint8_t* data, uint32_t data_size);
    };

    struct Header_PNG
    {
        Chunk_IHDR ihdr;

        // seeker est placé sur le premier chunk
        static EFileError ReadSignature(BaseFile& file, uint64_t& seeker);
    };
} // namespace fm
