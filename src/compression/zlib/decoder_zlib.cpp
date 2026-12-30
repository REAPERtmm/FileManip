#include <compression/zlib/decoder_zlib.h>

#include <compression/deflate/decoder_deflate.h>
#include <compression/zlib/header_zlib.h>
#include <helper/bit_helper.h>
#include <helper/checksum_helper.h>

namespace fm
{
    Decoder_ZLIB::Decoder_ZLIB(std::span<const uint8_t> input) : m_input(input)
    {
    }

    EFileError Decoder_ZLIB::Decode(std::vector<uint8_t>& output, uint64_t max_size) const
    {
        output.clear();

        Header_ZLIB header;
        EFileError error = header.Read(m_input);
        if (error != EFileError::OK)
            return error;
        if (header.hasDictionary) // le dictionnaire n'est pas dans le flux
            return HANDLE_ERROR(EFileError::NOT_SUPPORTED);

        const std::span<const uint8_t> compressed = m_input.subspan(Header_ZLIB::BYTE_SIZE);
        Decoder_DEFLATE decoder(compressed);
        error = decoder.Decode(output, max_size);
        if (error != EFileError::OK)
            return error;

        uint32_t checksum = 0;
        BitReader reader;
        reader.Reset(compressed.subspan(decoder.GetConsumedBytes()));
        reader.Read(checksum, EBitOrder::LSB_FIRST, EEndianness::BIG);
        if (reader.HasOverflowed())
        {
            output.clear();
            return HANDLE_ERROR(EFileError::READ_ERROR);
        }
        if (checksum != ChecksumHelper::Adler32(output.data(), output.size()))
        {
            output.clear();
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);
        }
        return EFileError::OK;
    }
} // namespace fm
