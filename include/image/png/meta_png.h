#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <helper/color_helper.h>
#include <image/png/chunk_png.h>
#include <image/png/header_png.h>

namespace fm
{
    enum class ERenderingIntent_PNG : uint8_t
    {
        PERCEPTUAL            = 0,
        RELATIVE_COLORIMETRIC = 1,
        SATURATION            = 2,
        ABSOLUTE_COLORIMETRIC = 3,
    };

    enum class EPhysicalUnit_PNG : uint8_t
    {
        UNKNOWN = 0,
        METER   = 1
    };

    // Chaque Read() renvoie false si les données ne respectent pas le format du chunk

    struct Chunk_GAMA
    {
        uint32_t gamma = 0; // * 100 000

        bool Read(const uint8_t* data, uint32_t data_size);
    };

    // Coordonnées * 100 000
    struct Chunk_CHRM
    {
        uint32_t whitePointX = 0;
        uint32_t whitePointY = 0;
        uint32_t redPointX   = 0;
        uint32_t redPointY   = 0;
        uint32_t greenPointX = 0;
        uint32_t greenPointY = 0;
        uint32_t bluePointX  = 0;
        uint32_t bluePointY  = 0;

        bool Read(const uint8_t* data, uint32_t data_size);
    };

    struct Chunk_SRGB
    {
        ERenderingIntent_PNG intent = ERenderingIntent_PNG::PERCEPTUAL;

        bool Read(const uint8_t* data, uint32_t data_size);
    };

    struct Chunk_ICCP
    {
        std::string profileName;
        uint8_t compressionMethod = 0;
        std::vector<uint8_t> compressedProfile;

        bool Read(const uint8_t* data, uint32_t data_size);
    };

    struct Chunk_BKGD
    {
        // gris, couleur ou index de palette selon le type de couleur de l'image
        std::variant<uint16_t, ColorRGB16u, uint8_t> value;

        bool Read(const uint8_t* data, uint32_t data_size, EColorType_PNG color_type);
    };

    struct Chunk_PHYS
    {
        uint32_t pixelPerUnitX = 0;
        uint32_t pixelPerUnitY = 0;
        EPhysicalUnit_PNG unit = EPhysicalUnit_PNG::UNKNOWN;

        bool Read(const uint8_t* data, uint32_t data_size);
    };

    // Nombre de bits significatifs par canal d'origine
    struct Chunk_SBIT
    {
        std::vector<uint8_t> bitsByChannel; // dans l'ordre des canaux de l'image (G, GA, RGB ou RGBA)

        bool Read(const uint8_t* data, uint32_t data_size, EColorType_PNG color_type);
    };

    struct PaletteEntry_SPLT
    {
        ColorRGBA16u color; // sur 8 ou 16 bits selon sampleDepth
        uint16_t frequency = 0;
    };

    struct Chunk_SPLT
    {
        std::string name;
        uint8_t sampleDepth = 0;
        std::vector<PaletteEntry_SPLT> entries;

        bool Read(const uint8_t* data, uint32_t data_size);
    };

    struct Chunk_HIST
    {
        std::vector<uint16_t> frequencies; // une par entrée de PLTE

        bool Read(const uint8_t* data, uint32_t data_size);
    };

    struct Chunk_TIME
    {
        uint16_t year  = 0;
        uint8_t month  = 0;
        uint8_t day    = 0;
        uint8_t hour   = 0;
        uint8_t minute = 0;
        uint8_t second = 0;

        bool Read(const uint8_t* data, uint32_t data_size);
    };

    // Informations facultatives, sans effet sur le décodage des pixels
    struct Meta_PNG
    {
        std::optional<Chunk_GAMA> gama;
        std::optional<Chunk_CHRM> chrm;
        std::optional<Chunk_SRGB> srgb;
        std::optional<Chunk_ICCP> iccp;
        std::optional<Chunk_BKGD> bkgd;
        std::optional<Chunk_PHYS> phys;
        std::optional<Chunk_SBIT> sbit;
        std::optional<Chunk_HIST> hist;
        std::optional<Chunk_TIME> time;
        std::vector<Chunk_SPLT> splt;

        // Range le chunk dans le champ correspondant. Les autres types et les chunks invalides sont ignorés.
        void ReadChunk(const Chunk_PNG& chunk, EColorType_PNG color_type);
    };
} // namespace fm
