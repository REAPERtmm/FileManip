#include <compression/zlib/encoder_zlib.h>

#include <compression/deflate/encoder_deflate.h>
#include <compression/zlib/header_zlib.h>
#include <helper/checksum_helper.h>

namespace fm
{
    Encoder_ZLIB::Encoder_ZLIB(std::span<const uint8_t> input) : m_input(input)
    {
    }

    EFileError Encoder_ZLIB::Encode(std::vector<uint8_t>& output, EBlockType_DEFLATE type) const
    {
        output.clear();

        std::vector<uint8_t> compressed;
        const EFileError error = Encoder_DEFLATE(m_input).Encode(compressed, type);
        if (error != EFileError::OK)
            return error;

        const auto header       = Header_ZLIB{}.Write();
        const uint32_t checksum = ChecksumHelper::Adler32(m_input.data(), m_input.size());

        output.reserve(header.size() + compressed.size() + sizeof(checksum));
        output.insert(output.end(), header.begin(), header.end());
        output.insert(output.end(), compressed.begin(), compressed.end());
        for (int shift = 24; shift >= 0; shift -= 8) // big endian
        {
            output.push_back(static_cast<uint8_t>(checksum >> shift));
        }
        return EFileError::OK;
    }
} // namespace fm
