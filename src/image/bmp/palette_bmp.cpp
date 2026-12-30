#include <image/bmp/palette_bmp.h>

namespace fm
{
    EFileError Palette_BMP::Read(BaseFile& file, uint64_t& seeker, const Header_BMP& header)
    {
        colors.clear();
        if (header.GetBitsPerPixel() > 8)
            return EFileError::OK;

        // CORE : BGR, INFO : BGR suivi d'un octet réservé
        const uint64_t byte_per_color = header.IsCoreHeader() ? 3 : 4;
        uint64_t color_count          = 1ull << header.GetBitsPerPixel();
        if (header.InfoHeaderVersion() && header.infoHeader->infoV1.numColorInPalette != 0)
            color_count = header.infoHeader->infoV1.numColorInPalette;

        const uint64_t byte_size = byte_per_color * color_count;
        if (seeker + byte_size > file.GetFileByteSize())
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);

        std::vector<uint8_t> data(byte_size);
        const EFileError error = file.Read(data.data(), byte_size, seeker);
        if (error != EFileError::OK)
            return error;
        seeker += byte_size;

        colors.reserve(color_count);
        for (uint64_t i = 0; i < byte_size; i += byte_per_color)
        {
            colors.push_back({ static_cast<float>(data[i + 2]) / 255.0f,
                               static_cast<float>(data[i + 1]) / 255.0f,
                               static_cast<float>(data[i]) / 255.0f,
                               1.0f });
        }
        return EFileError::OK;
    }
} // namespace fm
