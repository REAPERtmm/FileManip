#pragma once

#include <cstdint>
#include <vector>

#include <file/stream/base_file.h>

namespace fm
{
    enum class EModeDCT_JPEG : uint8_t
    {
        UNKNOWN                             = 0x00,
        BASE                                = 0xC0,
        SEQUENTIAL                          = 0xC1,
        PROGRESSIVE                         = 0xC2,
        LOSSLESS                            = 0xC3,
        DIFFERENTIAL_SEQUENTIAL             = 0xC5,
        DIFFERENTIAL_PROGRESSIVE            = 0xC6,
        DIFFERENTIAL_LOSSLESS               = 0xC7,
        EXTENDED_SEQUENTIAL_ARITHMETIC      = 0xC9,
        PROGRESSIVE_ARITHMETIC              = 0xCA,
        LOSSLESS_ARITHMETIC                 = 0xCB,
        DIFFERENTIAL_SEQUENTIAL_ARITHMETIC  = 0xCD,
        DIFFERENTIAL_PROGRESSIVE_ARITHMETIC = 0xCE,
        DIFFERENTIAL_LOSSLESS_ARITHMETIC    = 0xCF,
    };

    struct Component_SOF
    {
        uint8_t componentId         = 0;
        uint8_t samplingFactor      = 0;
        uint8_t quantizationTableId = 0;
    };

    // Taille d'un segment : 2 octets big endian, eux-mêmes compris dans la taille
    uint16_t ReadSegmentLength(BaseFile& file, uint64_t start);

    // Le Read() de chaque segment renvoie la position du segment suivant
    struct Segment_SOF
    {
        uint16_t length      = 0;
        uint8_t precision    = 0;
        uint16_t height      = 0;
        uint16_t width       = 0;
        uint8_t numComponent = 0;
        std::vector<Component_SOF> components;
        EModeDCT_JPEG modeDCT = EModeDCT_JPEG::UNKNOWN;

        // SOF regroupe les marqueurs 0xC0 à 0xCF, sauf DHT (0xC4), JPG (0xC8) et DAC (0xCC)
        static bool IsMarker(uint8_t marker);

        uint64_t Read(BaseFile& file, uint64_t start, uint8_t marker);
    };

    struct Header_JPEG
    {
        Segment_SOF sof;
    };
} // namespace fm
