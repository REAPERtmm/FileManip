#pragma once

#include <cstdint>

namespace fm {
    struct ChecksumHelper {
        static uint32_t crc_table[256];
        static bool table_computed;

        static void make_crc_table();

        static uint32_t update_crc32(const uint8_t *data, uint32_t data_size, uint32_t crc = 0xFFFFFFFF);

        static uint32_t finalize_crc32(uint32_t crc);

        static bool check_crc32(uint32_t value, uint8_t* data, uint32_t data_size);

        static uint32_t Adler32(const uint8_t* data, uint64_t data_size);
    };
} // fm