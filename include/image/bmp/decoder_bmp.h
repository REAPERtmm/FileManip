#pragma once

#include <cstdint>
#include <vector>

#include <image/bmp/header_bmp.h>
#include <image/bmp/palette_bmp.h>
#include <image/image_data.h>

namespace fm
{
    // Transforme les pixels du fichier en ImageData. N'existe que le temps du décodage.
    class Decoder_BMP
    {
        BaseFile& m_file;
        const Header_BMP& m_header;
        const Palette_BMP& m_palette;
        std::vector<ColorRGBA32f> m_pixels;

        // y suit l'ordre des lignes du fichier. Les positions hors de l'image sont ignorées.
        void SetPixel(uint64_t x, uint64_t y, const ColorRGBA32f& color);

        // Ignore les index hors de la palette
        void SetPixelFromPalette(uint64_t x, uint64_t y, uint64_t palette_index);

        EFileError DecodeRaw();

        void DecodeRowPalette(const uint8_t* row, uint64_t y);

        void DecodeRowMask(const uint8_t* row, uint64_t y);

        void DecodeRowBGR(const uint8_t* row, uint64_t y);

        EFileError DecodeRLE();

        // Valeur du canal entre 0 et 1, sans perte de précision quelle que soit sa largeur en bits
        static float ApplyMask(uint32_t pixel, uint32_t mask);

    public:
        Decoder_BMP(BaseFile& file, const Header_BMP& header, const Palette_BMP& palette);

        EFileError Decode(ImageData& output);
    };
} // namespace fm
