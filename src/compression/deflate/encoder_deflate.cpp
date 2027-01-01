#include <compression/deflate/encoder_deflate.h>

#include <compression/huffman/huffman_length.h>

#include <algorithm>
#include <ranges>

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

                error = WriteDynamicTables(output, literal_lengths, distance_lengths);
                if (error != EFileError::OK)
                    return HANDLE_ERROR(error);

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

    EFileError Encoder_DEFLATE::WriteDynamicTables(BitWriter& writer, std::span<const uint8_t> literal_lengths, std::span<const uint8_t> distance_lengths) const
    {
        uint16_t litteral_count = literal_lengths.size();
        while (litteral_count > 0 && literal_lengths[litteral_count - 1] == 0)
        {
            --litteral_count;
        }
        litteral_count = std::max<uint16_t>(257, litteral_count);

        uint16_t distance_count = distance_lengths.size();
        while (distance_count > 0 && distance_lengths[distance_count - 1] == 0)
        {
            --distance_count;
        }
        distance_count = std::max<uint16_t>(1, distance_count);

        std::vector<uint8_t> all_lengths{};
        all_lengths.resize(litteral_count + distance_count);
        memcpy(all_lengths.data(), literal_lengths.data(), litteral_count);
        memcpy(all_lengths.data() + litteral_count, distance_lengths.data(), distance_count);

        std::array<uint64_t, Table_DEFLATE::MAX_CODE_LENGTH_COUNT> counts{};
        for (auto& length : all_lengths)
        {
            counts[length]++;
        }

        constexpr uint64_t MAX_CODE_BIT_COUNT = 7;
        std::vector<uint8_t> code_lengths     = MakeHuffmanLengthsFromFrequencies(counts, MAX_CODE_BIT_COUNT);
        HuffmanTable code_length_table{};

        auto error = code_length_table.BuildFromLengths(code_lengths);
        if (error != EFileError::OK)
        {
            return HANDLE_ERROR(error);
        }

        uint16_t code_length_count = Table_DEFLATE::MAX_CODE_LENGTH_COUNT;
        for (int16_t i = 0; i < Table_DEFLATE::MAX_CODE_LENGTH_COUNT; ++i)
        {
            if (code_lengths[Table_DEFLATE::CODE_LENGTH_ORDER[Table_DEFLATE::MAX_CODE_LENGTH_COUNT - i - 1]] != 0)
                break;
            code_length_count--;
            if (code_length_count == 4)
                break;
        }

        writer.WriteBitsLSB(litteral_count - 257, 5);
        writer.WriteBitsLSB(distance_count - 1, 5);
        writer.WriteBitsLSB(code_length_count - 4, 4);

        for (uint16_t i = 0; i < code_length_count; ++i)
        {
            writer.WriteBitsLSB(code_lengths[Table_DEFLATE::CODE_LENGTH_ORDER[i]], 3);
        }

        for (auto length : all_lengths)
        {
            auto error = code_length_table.WriteSymbol(writer, length);
            if (error != EFileError::OK)
                return HANDLE_ERROR(error);
        }

        return EFileError::OK;
    }

    EFileError Encoder_DEFLATE::WriteCopy(BitWriter& writer, uint16_t length, uint16_t distance, const HuffmanTable& literal_table, const HuffmanTable& distance_table) const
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
