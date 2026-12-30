#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <file/stream/base_file.h>

namespace fm
{
    struct Component_SOS
    {
        [[nodiscard]] uint8_t TableDc() const { return tableDcAc >> 4; }
        [[nodiscard]] uint8_t TableAc() const { return tableDcAc & 0x0f; }
        uint8_t componentId;
        uint8_t tableDcAc;
    };

    struct HuffmanTable_JPEG
    {
        [[nodiscard]] uint8_t TableClass() const { return tableInfo >> 4; }
        [[nodiscard]] uint8_t TableId() const { return tableInfo & 0x0f; }
        uint8_t tableInfo;
        uint8_t numHuffmanCode[16];
        std::vector<uint8_t> values;
        uint32_t numValues;
    };

    struct Segment_DHT
    {
        static constexpr uint8_t MARKER = 0xC4;
        uint16_t length;
        std::vector<HuffmanTable_JPEG> huffmanTables;

        uint64_t Read(BaseFile& file, uint64_t start);
    };

    struct QuantizationTable_JPEG
    {
        [[nodiscard]] uint8_t TablePrecision() const { return tableInfo >> 4; }
        [[nodiscard]] uint8_t TableId() const { return tableInfo & 0x0f; }
        uint8_t tableInfo;
        std::array<uint16_t, 64> values;
    };

    struct Segment_DQT
    {
        static constexpr uint8_t MARKER = 0xDB;
        uint16_t length;
        std::vector<QuantizationTable_JPEG> quantizationTables;

        uint64_t Read(BaseFile& file, uint64_t start);
    };

    struct Segment_DRI
    {
        static constexpr uint8_t MARKER = 0xDD;
        uint16_t length                 = 0;
        uint16_t restartInterval        = 0;

        uint64_t Read(BaseFile& file, uint64_t start);
    };

    struct Segment_SOS
    {
        static constexpr uint8_t MARKER = 0xDA;
        uint16_t length;
        uint8_t numComponent;
        std::vector<Component_SOS> components;
        uint8_t spectralSelectionStart;
        uint8_t spectralSelectionEnd;
        uint8_t successiveApproximation;
        std::vector<std::vector<uint8_t>> segments;

        uint64_t Read(BaseFile& file, uint64_t start);
    };

    // Segments nécessaires au décodage des pixels. N'existe que le temps du décodage.
    struct ImageSegments_JPEG
    {
        std::vector<Segment_DHT> dht;
        std::vector<Segment_DQT> dqt;
        Segment_DRI dri;
        std::vector<Segment_SOS> sos;
    };
} // namespace fm
