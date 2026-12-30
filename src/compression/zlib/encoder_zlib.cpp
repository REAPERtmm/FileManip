#include <compression/zlib/encoder_zlib.h>

#include <compression/deflate/encoder_deflate.h>
#include <compression/zlib/header_zlib.h>
#include <helper/checksum_helper.h>

namespace fm
{
    Encoder_ZLIB::Encoder_ZLIB(std::span<const uint8_t> input) : m_input(input)
    {
    }

    EFileError Encoder_ZLIB::Encode(BitWriter& output, EBlockType_DEFLATE type) const
    {
        output.Reset();

        const auto header = Header_ZLIB{}.Write();
        output.WriteSpan(header.data(), header.size());

        const EFileError error = Encoder_DEFLATE(m_input).Encode(output, type);
        if (error != EFileError::OK)
            return error;

        const uint32_t checksum = ChecksumHelper::Adler32(m_input.data(), m_input.size());
        output.AlignToByte();
        output.Write(checksum, EBitOrder::LSB_FIRST, EEndianness::BIG);

        return EFileError::OK;
    }
} // namespace fm
