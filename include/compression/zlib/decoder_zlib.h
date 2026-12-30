#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include <file/file_error.h>

namespace fm
{
    // Décompresse un flux ZLIB : en-tête, données DEFLATE, checksum Adler-32.
    // Les données d'entrée ne sont pas copiées : elles doivent rester valides pendant Decode().
    class Decoder_ZLIB
    {
        std::span<const uint8_t> m_input;

    public:
        explicit Decoder_ZLIB(std::span<const uint8_t> input);

        // Remplace le contenu de output, laissé vide en cas d'erreur.
        // OUT_OF_BOUNDS si le résultat dépasse max_size : à fixer dès que les données ne sont pas de confiance,
        // car quelques Ko peuvent se décompresser en plusieurs Mo.
        EFileError Decode(std::vector<uint8_t>& output, uint64_t max_size = UINT64_MAX) const;
    };
} // namespace fm
