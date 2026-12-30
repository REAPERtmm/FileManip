#pragma once

#include <vector>

#include <helper/color_helper.h>
#include <image/bmp/header_bmp.h>

namespace fm
{
    // Vide au-delà de 8 bits par pixel
    struct Palette_BMP
    {
        std::vector<ColorRGBA32f> colors;

        // La palette suit directement l'en-tête. seeker est placé juste après.
        EFileError Read(BaseFile& file, uint64_t& seeker, const Header_BMP& header);
    };
} // namespace fm
