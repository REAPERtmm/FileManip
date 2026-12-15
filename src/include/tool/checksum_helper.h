#pragma once

#include <cstdint>

namespace fm
{
    struct ChecksumHelper
    {
        static uint32_t CRCTable[256];
        static bool TableComputed;

        static void MakeCRCTable();

        static uint32_t UpdateCRC32(const uint8_t* data, uint32_t data_size, uint32_t crc = 0xFFFFFFFF);

        static uint32_t FinalizeCRC32(uint32_t crc);

        static bool CheckCRC32(uint32_t value, uint8_t* data, uint32_t data_size);

        static uint32_t Adler32(const uint8_t* data, uint64_t data_size);
    };
} // namespace fm
