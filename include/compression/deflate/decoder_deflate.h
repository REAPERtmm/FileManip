#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include <compression/huffman/huffman_table.h>
#include <file/file_error.h>
#include <helper/bit_helper.h>

namespace fm
{
    // Décompresse un flux DEFLATE brut (sans emballage ZLIB, GZIP ou ZIP).
    // Les données d'entrée ne sont pas copiées : elles doivent rester valides pendant Decode().
    class Decoder_DEFLATE
    {
        std::span<const uint8_t> m_input;
        BitReader m_reader;
        uint64_t m_maxSize       = 0;
        uint64_t m_consumedBytes = 0;

        // Les blocs écrivent tous à la suite dans output, qui sert aussi de fenêtre pour les copies LZ77
        EFileError DecodeBlock(std::vector<uint8_t>& output, bool& is_final);

        EFileError DecodeStored(std::vector<uint8_t>& output);

        EFileError DecodeHuffman(std::vector<uint8_t>& output, const HuffmanTable& literal_table, const HuffmanTable& distance_table);

        EFileError ReadDynamicTables(HuffmanTable& literal_table, HuffmanTable& distance_table);

        // LZ77 : lit la distance, puis recopie length octets déjà décodés
        EFileError DecodeCopy(std::vector<uint8_t>& output, uint16_t length_symbol, const HuffmanTable& distance_table);

    public:
        explicit Decoder_DEFLATE(std::span<const uint8_t> input);

        // Remplace le contenu de output, laissé vide en cas d'erreur.
        // OUT_OF_BOUNDS si le résultat dépasse max_size.
        EFileError Decode(std::vector<uint8_t>& output, uint64_t max_size = UINT64_MAX);

        // Nombre d'octets d'entrée utilisés par le dernier Decode() réussi
        [[nodiscard]] uint64_t GetConsumedBytes() const;
    };
} // namespace fm
