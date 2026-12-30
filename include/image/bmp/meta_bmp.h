#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <image/bmp/header_bmp.h>

namespace fm
{
    struct ProfileICC_BMP
    {
        std::vector<uint8_t> data; // profil embarqué
        std::string linkedPath;    // ou chemin vers le fichier du profil
    };

    // Informations facultatives, sans effet sur le décodage des pixels
    struct Meta_BMP
    {
        ProfileICC_BMP iccProfile;

        void Read(BaseFile& file, uint64_t start, const Header_BMP& header);
    };
} // namespace fm
