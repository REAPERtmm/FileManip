#include <image/png/chunk_png.h>

#include <helper/bit_helper.h>
#include <helper/checksum_helper.h>

namespace fm
{
    EFileError Chunk_PNG::Read(BaseFile& file, uint64_t& seeker)
    {
        // taille, type, données, CRC
        uint8_t chunk_header[8];
        EFileError error = file.Read(chunk_header, sizeof(chunk_header), seeker);
        if (error != EFileError::OK)
            return error;
        seeker += sizeof(chunk_header);

        uint32_t data_size = 0;
        BitReader reader;
        reader.Reset(chunk_header);
        reader.Read(data_size, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(type);

        uint8_t chunk_crc[4];
        if (seeker + data_size + sizeof(chunk_crc) > file.GetFileByteSize())
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);

        data.resize(data_size);
        if (data_size > 0)
        {
            error = file.Read(data.data(), data_size, seeker);
            if (error != EFileError::OK)
                return error;
            seeker += data_size;
        }

        error = file.Read(chunk_crc, sizeof(chunk_crc), seeker);
        if (error != EFileError::OK)
            return error;
        seeker += sizeof(chunk_crc);
        reader.Reset(chunk_crc);
        reader.Read(crc, EBitOrder::LSB_FIRST, EEndianness::BIG);
        return EFileError::OK;
    }

    bool Chunk_PNG::IsValid() const
    {
        // Le CRC porte sur le type et les données
        uint32_t computed = ChecksumHelper::UpdateCRC32(BitHelper::PointerCast<uint8_t>(&type), sizeof(type));
        computed          = ChecksumHelper::UpdateCRC32(data.data(), static_cast<uint32_t>(data.size()), computed);
        return ChecksumHelper::FinalizeCRC32(computed) == crc;
    }

    bool Chunk_PLTE::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size == 0 || data_size % 3 != 0)
            return false;

        palette.reserve(data_size / 3);
        for (uint32_t i = 0; i < data_size; i += 3)
            palette.push_back({ data[i], data[i + 1], data[i + 2] });
        return true;
    }

    bool Chunk_TRNS::Read(const uint8_t* data, uint32_t data_size, EColorType_PNG color_type)
    {
        BitReader reader;
        reader.Reset({ data, data_size });
        switch (color_type)
        {
            case EColorType_PNG::GRAYSCALE:
                if (data_size != 2)
                    return false;
                reader.Read(value.emplace<uint16_t>(), EBitOrder::LSB_FIRST, EEndianness::BIG);
                return true;
            case EColorType_PNG::TRUE_COLOR:
                if (data_size != 6)
                    return false;
                reader.ReadSpan(&value.emplace<ColorRGB16u>(), 3, sizeof(uint16_t), EBitOrder::LSB_FIRST, EEndianness::BIG);
                return true;
            case EColorType_PNG::INDEXED:
                value = std::vector<uint8_t>(data, data + data_size);
                return true;
            default: // interdit si l'image a déjà un canal alpha
                return false;
        }
    }
} // namespace fm
