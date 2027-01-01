#pragma once


#include <cstdint>
#include <span>

#include <compression/deflate/table_deflate.h>
#include <compression/deflate/token_deflate.h>
#include <file/file_error.h>
#include <helper/bit_helper.h>

namespace fm
{
    // Compresse vers un flux DEFLATE brut (sans emballage ZLIB, GZIP ou ZIP).
    // Les données d'entrée ne sont pas copiées : elles doivent rester valides pendant Encode().
    class Encoder_DEFLATE
    {
        std::span<const uint8_t> m_input;

        void EncodeStored(BitWriter& writer) const;

        EFileError EncodeHuffman(BitWriter& writer, std::span<Token_DEFLATE> tokens, const HuffmanTable& literal_table, const HuffmanTable& distance_table) const;

        EFileError WriteDynamicTables(BitWriter& writer, std::span<const uint8_t> literal_lengths, std::span<const uint8_t> distance_lengths) const;

        EFileError WriteCopy(BitWriter& writer, uint16_t length, uint16_t distance,
                             const HuffmanTable& literal_table, const HuffmanTable& distance_table) const;

    public:
        explicit Encoder_DEFLATE(std::span<const uint8_t> input);

        // Remplace le contenu de output, laissé vide en cas d'erreur
        EFileError Encode(BitWriter& output, EBlockType_DEFLATE type = EBlockType_DEFLATE::HUFFMAN_FIXED) const;
    };
} // namespace fm
