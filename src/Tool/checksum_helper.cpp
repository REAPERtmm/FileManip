#include "Tool/checksum_helper.h"

bool fm::ChecksumHelper::table_computed = false;
uint32_t fm::ChecksumHelper::crc_table[256] = {};

namespace fm {

    void ChecksumHelper::make_crc_table() {
        for (uint32_t n = 0; n < 256; n++) {
            uint32_t c = n;
            for (int k = 0; k < 8; k++) {
                if (c & 1)
                    c = 0xEDB88320 ^ (c >> 1);
                else
                    c = c >> 1;
            }
            crc_table[n] = c;
        }
    }

    uint32_t ChecksumHelper::update_crc32(const uint8_t *data, uint32_t data_size, uint32_t crc) {
        if (table_computed == false) {
            make_crc_table();
            table_computed = true;
        }

        for (uint64_t n = 0; n < data_size; n++) {
            crc = crc_table[(crc ^ data[n]) & 0xFF] ^ (crc >> 8);
        }

        return crc;
    }

    uint32_t ChecksumHelper::finalize_crc32(uint32_t crc)  {
        return crc ^ 0xFFFFFFFF;
    }

    bool ChecksumHelper::check_crc32(uint32_t value, uint8_t *data, uint32_t data_size)  {
        return finalize_crc32(update_crc32(data, data_size)) == value;
    }

    uint32_t ChecksumHelper::Adler32(const uint8_t *data, uint64_t data_size)  {
        uint32_t a = 1, b = 0;
        for (uint64_t i = 0; i < data_size; i++) {
            constexpr uint32_t MOD = 65521;
            a = (a + data[i]) % MOD;
            b = (b + a) % MOD;
        }
        return (b << 16) | a;
    }
} // fm