#include <image/png/header_png.h>

#include <helper/bit_helper.h>

namespace fm
{
    bool Chunk_IHDR::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size != 13)
            return false;

        width        = BitHelper::ReadBigEndian32(data);
        height       = BitHelper::ReadBigEndian32(data + 4);
        bitDepth     = data[8];
        colorType    = static_cast<EColorType_PNG>(data[9]);
        compression  = data[10];
        filterMethod = data[11];
        interlace    = data[12];

        // La spécification limite les dimensions à 31 bits
        constexpr uint32_t MAX_DIMENSION = 0x7FFFFFFF;
        return width > 0 && height > 0 && width <= MAX_DIMENSION && height <= MAX_DIMENSION;
    }

    EFileError Header_PNG::ReadSignature(BaseFile& file, uint64_t& seeker)
    {
        std::array<uint8_t, PNG_SIGNATURE.size()> signature{};
        const EFileError error = file.Read(signature.data(), signature.size(), seeker);
        if (error != EFileError::OK)
            return error;
        if (signature != PNG_SIGNATURE)
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);

        seeker += signature.size();
        return EFileError::OK;
    }
} // namespace fm
