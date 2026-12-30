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

        BitWriter writer{};
        writer.WriteSpan(header.data(), header.size());
        writer.WriteSpan(compressed.data(), compressed.size());
        writer.Write(checksum, EBitOrder::LSB_FIRST, EEndianness::BIG);

        output.resize(writer.BytesWritten());
        memcpy(output.data(), writer.Data(), writer.BytesWritten());

        return EFileError::OK;
    }
} // namespace fm
