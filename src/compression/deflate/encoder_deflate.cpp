#include <compression/deflate/encoder_deflate.h>

#include <compression/huffman/huffman_length.h>

#include <algorithm>

namespace fm
{
    namespace
    {
        void WriteBlockHeader(BitWriter& writer, bool is_final, EBlockType_DEFLATE type)
        {
            writer.WriteBit(is_final);
            writer.WriteBitsLSB(static_cast<uint64_t>(type), 2);
        }

        void CountSymbols(const std::vector<Token_DEFLATE>& tokens, std::array<uint64_t, Table_DEFLATE::MAX_LITERAL_COUNT>& literal_frequencies, std::array<uint64_t, Table_DEFLATE::MAX_DISTANCE_COUNT>& distance_frequencies)
        {
            for (auto& token : tokens)
            {
                if (token.length == 0)
                {
                    literal_frequencies[token.literal]++;
                }
                else
                {
                    uint16_t length_index   = Table_DEFLATE::GetRangeIndex(Table_DEFLATE::LENGTH_RANGES, token.length);
                    uint16_t distance_index = Table_DEFLATE::GetRangeIndex(Table_DEFLATE::DISTANCE_RANGES, token.distance);

                    literal_frequencies[Table_DEFLATE::FIRST_LENGTH_SYMBOL + length_index]++;
                    distance_frequencies[distance_index]++;
                }
            }
            literal_frequencies[Table_DEFLATE::END_OF_BLOCK]++;
        }

    } // namespace

    Encoder_DEFLATE::Encoder_DEFLATE(std::span<const uint8_t> input) : m_input(input)
    {
    }

    EFileError Encoder_DEFLATE::Encode(BitWriter& output, EBlockType_DEFLATE type) const
    {
        switch (type)
        {
            case EBlockType_DEFLATE::STORED:
                EncodeStored(output);
                break;
            case EBlockType_DEFLATE::HUFFMAN_FIXED:
            {
                WriteBlockHeader(output, true, type);

                auto tokens            = FindTokens(m_input);
                const EFileError error = EncodeHuffman(output, tokens, Table_DEFLATE::GetFixedLiteralTable(), Table_DEFLATE::GetFixedDistanceTable());
                if (error != EFileError::OK)
                    return error;

                break;
            }
            case EBlockType_DEFLATE::HUFFMAN_DYNAMIC:
            {
                WriteBlockHeader(output, true, type);
                std::array<uint64_t, Table_DEFLATE::MAX_LITERAL_COUNT> literal_frequencies{};
                std::array<uint64_t, Table_DEFLATE::MAX_DISTANCE_COUNT> distance_frequencies{};

                auto tokens = FindTokens(m_input);
                CountSymbols(tokens, literal_frequencies, distance_frequencies);

                const std::vector<uint8_t> literal_lengths  = MakeHuffmanLengthsFromFrequencies(literal_frequencies, Table_DEFLATE::MAX_CODE_BIT_COUNT);
                const std::vector<uint8_t> distance_lengths = MakeHuffmanLengthsFromFrequencies(distance_frequencies, Table_DEFLATE::MAX_CODE_BIT_COUNT);

                HuffmanTable literal_table{};
                EFileError error = literal_table.BuildFromLengths(literal_lengths);
                if (error != EFileError::OK)
                    return HANDLE_ERROR(error);

                HuffmanTable distance_table{};
                error = distance_table.BuildFromLengths(distance_lengths);
                if (error != EFileError::OK)
                    return HANDLE_ERROR(error);

                // TODO: write both huffman tables
                return HANDLE_ERROR(EFileError::NOT_SUPPORTED);

                error = EncodeHuffman(output, tokens, literal_table, distance_table);
                if (error != EFileError::OK)
                    return HANDLE_ERROR(error);
                break;
            }
            default:
                // TODO: HUFFMAN_DYNAMIC : calculer les longueurs selon la fréquence des symboles, puis les transmettre
                return HANDLE_ERROR(EFileError::NOT_SUPPORTED);
        }

        return EFileError::OK;
    }

    void Encoder_DEFLATE::EncodeStored(BitWriter& writer) const
    {
        // Un bloc contient au plus 65535 octets. Une entrée vide donne un seul bloc, vide.
        std::span<const uint8_t> remaining = m_input;
        do
        {
            const std::span<const uint8_t> block = remaining.first(std::min<uint64_t>(remaining.size(), Table_DEFLATE::MAX_STORED_SIZE));
            remaining                            = remaining.subspan(block.size());

            WriteBlockHeader(writer, remaining.empty(), EBlockType_DEFLATE::STORED);
            writer.AlignToByte();
            writer.WriteBitsLSB(block.size(), 16);
            writer.WriteBitsLSB(block.size() ^ 0xFFFF, 16);
            for (const uint8_t byte : block)
            {
                writer.WriteBitsLSB(byte, 8);
            }
        } while (remaining.empty() == false);
    }

    EFileError Encoder_DEFLATE::EncodeHuffman(BitWriter& writer, std::span<Token_DEFLATE> tokens, const HuffmanTable& literal_table, const HuffmanTable& distance_table) const
    {
        // TODO: LZ77 : remplacer les répétitions par des couples (longueur, distance)
        for (const Token_DEFLATE& token : tokens)
        {
            if (token.distance == 0)
            {
                const EFileError error = literal_table.WriteSymbol(writer, token.literal);
                if (error != EFileError::OK)
                    return error;
            }
            else
            {
                EFileError error = WriteCopy(writer, token.length, token.distance, literal_table, distance_table);
                if (error != EFileError::OK)
                    return error;
            }
        }
        return literal_table.WriteSymbol(writer, Table_DEFLATE::END_OF_BLOCK);
    }

    EFileError Encoder_DEFLATE::WriteCopy(BitWriter& writer, uint16_t length, uint16_t distance, const HuffmanTable& literal_table, const HuffmanTable& distance_table)
    {
        uint16_t index_length = Table_DEFLATE::GetRangeIndex(Table_DEFLATE::LENGTH_RANGES, length);
        EFileError error      = literal_table.WriteSymbol(writer, Table_DEFLATE::FIRST_LENGTH_SYMBOL + index_length);
        if (error != EFileError::OK)
            return HANDLE_ERROR(error);
        writer.WriteBitsLSB(length - Table_DEFLATE::LENGTH_RANGES[index_length].base, Table_DEFLATE::LENGTH_RANGES[index_length].extraBitCount);

        uint16_t index_distances = Table_DEFLATE::GetRangeIndex(Table_DEFLATE::DISTANCE_RANGES, distance);
        error                    = distance_table.WriteSymbol(writer, index_distances);
        if (error != EFileError::OK)
            return HANDLE_ERROR(error);
        writer.WriteBitsLSB(distance - Table_DEFLATE::DISTANCE_RANGES[index_distances].base, Table_DEFLATE::DISTANCE_RANGES[index_distances].extraBitCount);

        return EFileError::OK;
    }
} // namespace fm
