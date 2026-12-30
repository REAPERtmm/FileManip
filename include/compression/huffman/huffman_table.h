#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include <file/file_error.h>
#include <helper/bit_helper.h>

namespace fm
{
    struct HuffmanCode
    {
        uint32_t code    = 0; // le premier bit à lire est celui de poids fort
        uint8_t bitCount = 0;
        uint16_t symbol  = 0;
    };

    // Table de Huffman, dans les deux sens : lecture et écriture d'un symbole.
    // Ne dépend d'aucun format : seule la façon de la construire change.
    class HuffmanTable
    {
        static constexpr int32_t NONE = -1;

        // Les nœuds sont désignés par leur position dans m_nodes
        struct Node
        {
            std::array<int32_t, 2> children = { NONE, NONE }; // selon le bit lu
            int32_t codeIndex               = NONE;           // position dans m_codes si c'est une feuille
        };

        std::vector<HuffmanCode> m_codes;
        std::vector<Node> m_nodes;
        std::vector<int32_t> m_codeIndexBySymbol;
        bool m_isComplete = false;

        // false si le code est le début d'un autre, ou l'inverse
        bool Insert(int32_t code_index);

        void Clear();

    public:
        static constexpr uint8_t MAX_BIT_COUNT = 32;

        // Codes canoniques : lengths[symbole] = nombre de bits, 0 si le symbole est absent
        EFileError BuildFromLengths(std::span<const uint8_t> lengths);

        // Codes quelconques, tant qu'aucun n'est le début d'un autre
        EFileError BuildFromCodes(std::span<const HuffmanCode> codes);

        [[nodiscard]] bool IsEmpty() const;

        // true si n'importe quelle suite de bits mène à un symbole.
        // Une table incomplète est utilisable : c'est à chaque format de décider s'il l'accepte.
        [[nodiscard]] bool IsComplete() const;

        // INVALID_FORMAT si les bits ne correspondent à aucun symbole, READ_ERROR s'il n'y a plus de données
        EFileError ReadSymbol(BitReader& reader, uint16_t& symbol) const;

        // INVALID_ARG si le symbole n'est pas dans la table
        EFileError WriteSymbol(BitWriter& writer, uint16_t symbol) const;
    };
} // namespace fm
