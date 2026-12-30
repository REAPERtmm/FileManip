#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include <compression/deflate/table_deflate.h>
#include <file/file_error.h>

namespace fm
{
    // Compresse vers un flux ZLIB : en-tête, données DEFLATE, checksum Adler-32.
    // Les données d'entrée ne sont pas copiées : elles doivent rester valides pendant Encode().
    class Encoder_ZLIB
    {
        std::span<const uint8_t> m_input;

    public:
        explicit Encoder_ZLIB(std::span<const uint8_t> input);

        // Remplace le contenu de output, laissé vide en cas d'erreur
        EFileError Encode(std::vector<uint8_t>& output, EBlockType_DEFLATE type = EBlockType_DEFLATE::HUFFMAN_FIXED) const;
    };
} // namespace fm
