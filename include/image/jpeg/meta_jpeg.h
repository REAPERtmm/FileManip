#pragma once

#include <cstdint>
#include <vector>

#include <file/stream/base_file.h>

namespace fm
{
    struct Segment_APP
    {
        static constexpr uint8_t MARKER = 0xE0;
        uint16_t length                 = 0;
        std::vector<uint8_t> data;

        uint64_t Read(BaseFile& file, uint64_t start);
    };

    // Informations facultatives, sans effet sur le décodage des pixels
    struct Meta_JPEG
    {
        std::vector<Segment_APP> app;
    };
} // namespace fm
