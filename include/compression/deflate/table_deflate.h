#pragma once

#include <array>
#include <cstdint>

#include <compression/huffman/huffman_table.h>

namespace fm
{
    enum class EBlockType_DEFLATE : uint8_t
    {
        STORED          = 0b00, // octets copiés tels quels
        HUFFMAN_FIXED   = 0b01, // tables imposées par la norme
        HUFFMAN_DYNAMIC = 0b10  // tables transmises au début du bloc
    };

    // Constantes et tables imposées par la norme DEFLATE (RFC 1951)
    struct Table_DEFLATE
    {
        // Une longueur ou une distance vaut base + la valeur des bits qui suivent le symbole
        struct Range
        {
            uint16_t base;
            uint8_t extraBitCount;
        };

        // Symboles : 0-255 = un octet, 256 = fin du bloc, 257-285 = une longueur
        static constexpr uint16_t END_OF_BLOCK        = 256;
        static constexpr uint16_t FIRST_LENGTH_SYMBOL = 257;

        static constexpr uint32_t MAX_STORED_SIZE = 65535;

        // Tailles maximales des tables d'un bloc dynamique
        static constexpr uint32_t MAX_LITERAL_COUNT     = 286;
        static constexpr uint32_t MAX_DISTANCE_COUNT    = 30;
        static constexpr uint32_t MAX_CODE_LENGTH_COUNT = 19;
        static constexpr uint8_t MAX_CODE_BIT_COUNT     = 15;

        // clang-format off
        // LENGTH_RANGES[symbole - FIRST_LENGTH_SYMBOL]
        static constexpr std::array<Range, 29> LENGTH_RANGES = { {
            { 3, 0 }, { 4, 0 }, { 5, 0 }, { 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 10, 0 },
            { 11, 1 }, { 13, 1 }, { 15, 1 }, { 17, 1 }, { 19, 2 }, { 23, 2 }, { 27, 2 }, { 31, 2 },
            { 35, 3 }, { 43, 3 }, { 51, 3 }, { 59, 3 }, { 67, 4 }, { 83, 4 }, { 99, 4 }, { 115, 4 },
            { 131, 5 }, { 163, 5 }, { 195, 5 }, { 227, 5 }, { 258, 0 }
        } };

        // DISTANCE_RANGES[symbole]
        static constexpr std::array<Range, 30> DISTANCE_RANGES = { {
            { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 1 }, { 7, 1 }, { 9, 2 }, { 13, 2 },
            { 17, 3 }, { 25, 3 }, { 33, 4 }, { 49, 4 }, { 65, 5 }, { 97, 5 }, { 129, 6 }, { 193, 6 },
            { 257, 7 }, { 385, 7 }, { 513, 8 }, { 769, 8 }, { 1025, 9 }, { 1537, 9 }, { 2049, 10 }, { 3073, 10 },
            { 4097, 11 }, { 6145, 11 }, { 8193, 12 }, { 12289, 12 }, { 16385, 13 }, { 24577, 13 }
        } };
        // clang-format on

        // Ordre dans lequel un bloc dynamique transmet les longueurs de sa première table
        static constexpr std::array<uint8_t, MAX_CODE_LENGTH_COUNT> CODE_LENGTH_ORDER = {
            16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
        };

        template <size_t N>
        static constexpr uint16_t GetRangeIndex(const std::array<Range, N>& ranges, uint16_t tested)
        {
            uint16_t index = 0;
            for (auto range : ranges)
            {
                if (range.base > tested)
                    break;
                index++;
            }
            return index - 1;
        }

        // Tables des blocs HUFFMAN_FIXED
        static const HuffmanTable& GetFixedLiteralTable();

        static const HuffmanTable& GetFixedDistanceTable();
    };
} // namespace fm
