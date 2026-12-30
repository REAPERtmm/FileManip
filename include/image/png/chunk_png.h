#pragma once

#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

#include <file/stream/base_file.h>
#include <helper/color_helper.h>
#include <image/png/header_png.h>

namespace fm
{
    enum class EChunkType_PNG : uint32_t
    {
        IHDR = 0x52444849,
        PLTE = 0x45544C50,
        IDAT = 0x54414449,
        IEND = 0x444E4549,

        TRNS = 0x534E5274,
        GAMA = 0x414D4167,
        CHRM = 0x4D524863,
        SRGB = 0x42475273,
        ICCP = 0x50434369,
        TEXT = 0x74584574,
        ZTXT = 0x7458547A,
        ITXT = 0x74585469,
        BKGD = 0x44474B62,
        PHYS = 0x73594870,
        SBIT = 0x54494273,
        SPLT = 0x544C5073,
        HIST = 0x54534968,
        TIME = 0x454D4974,
    };

    // Un chunk brut, dont le CRC n'est pas encore vérifié
    struct Chunk_PNG
    {
        EChunkType_PNG type = EChunkType_PNG::IEND;
        std::vector<uint8_t> data;
        uint32_t crc = 0;

        // seeker est placé sur le chunk suivant
        EFileError Read(BaseFile& file, uint64_t& seeker);

        [[nodiscard]] bool IsValid() const;
    };

    struct Chunk_PLTE
    {
        std::vector<ColorRGB8u> palette;

        bool Read(const uint8_t* data, uint32_t data_size);
    };

    struct Chunk_TRNS
    {
        // gris transparent (GRAYSCALE), couleur transparente (TRUE_COLOR) ou alpha de chaque entrée de palette (INDEXED)
        std::variant<uint16_t, ColorRGB16u, std::vector<uint8_t>> value;

        bool Read(const uint8_t* data, uint32_t data_size, EColorType_PNG color_type);
    };

    // Chunks nécessaires au décodage des pixels. N'existe que le temps du décodage.
    struct ImageChunks_PNG
    {
        std::optional<Chunk_PLTE> plte;
        std::optional<Chunk_TRNS> trns;
    };
} // namespace fm
