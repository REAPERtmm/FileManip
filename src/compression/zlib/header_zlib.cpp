#include <compression/zlib/header_zlib.h>

#include <helper/bit_helper.h>

namespace fm
{
    EFileError Header_ZLIB::Read(std::span<const uint8_t> input)
    {
        if (input.size() < BYTE_SIZE)
            return HANDLE_ERROR(EFileError::READ_ERROR);

        // Les deux octets, lus comme un nombre, forment toujours un multiple de 31
        uint16_t control = 0;
        BitReader reader;
        reader.Reset(input);
        reader.Read(control, EBitOrder::LSB_FIRST, EEndianness::BIG);
        if (control % 31 != 0)
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);

        windowSizeId  = input[0] >> 4;
        level         = input[1] >> 6;
        hasDictionary = (input[1] & 0b00100000) != 0;

        if ((input[0] & 0x0f) != METHOD_DEFLATE || windowSizeId > MAX_WINDOW_SIZE_ID)
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);
        return EFileError::OK;
    }

    std::array<uint8_t, Header_ZLIB::BYTE_SIZE> Header_ZLIB::Write() const
    {
        const uint8_t first  = static_cast<uint8_t>(METHOD_DEFLATE | windowSizeId << 4);
        const uint8_t second = static_cast<uint8_t>(level << 6 | (hasDictionary ? 0b00100000 : 0));

        // Complète les 5 derniers bits pour obtenir un multiple de 31
        const uint32_t remainder = (first * 256 + second) % 31;
        return { first, static_cast<uint8_t>(second + (31 - remainder) % 31) };
    }
} // namespace fm
