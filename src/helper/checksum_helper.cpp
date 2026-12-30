#include <helper/checksum_helper.h>

bool fm::ChecksumHelper::TableComputed     = false;
uint32_t fm::ChecksumHelper::CRCTable[256] = {};

namespace fm
{
    void ChecksumHelper::MakeCRCTable()
    {
        for (uint32_t n = 0; n < 256; n++)
        {
            uint32_t c = n;
            for (int k = 0; k < 8; k++)
            {
                if (c & 1)
                    c = 0xEDB88320 ^ (c >> 1);
                else
                    c = c >> 1;
            }
            CRCTable[n] = c;
        }
    }

    uint32_t ChecksumHelper::UpdateCRC32(const uint8_t* data, uint32_t data_size, uint32_t crc)
    {
        if (TableComputed == false)
        {
            MakeCRCTable();
            TableComputed = true;
        }

        for (uint64_t n = 0; n < data_size; n++)
        {
            crc = CRCTable[(crc ^ data[n]) & 0xFF] ^ (crc >> 8);
        }

        return crc;
    }

    uint32_t ChecksumHelper::FinalizeCRC32(uint32_t crc)
    {
        return crc ^ 0xFFFFFFFF;
    }

    bool ChecksumHelper::CheckCRC32(uint32_t value, uint8_t* data, uint32_t data_size)
    {
        return FinalizeCRC32(UpdateCRC32(data, data_size)) == value;
    }

    uint32_t ChecksumHelper::Adler32(const uint8_t* data, uint64_t data_size)
    {
        uint32_t a = 1, b = 0;
        for (uint64_t i = 0; i < data_size; i++)
        {
            constexpr uint32_t MOD = 65521;
            a                      = (a + data[i]) % MOD;
            b                      = (b + a) % MOD;
        }
        return (b << 16) | a;
    }
} // namespace fm
