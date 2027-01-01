#include <compression/deflate/decoder_deflate.h>

#include <algorithm>
#include <array>

#include <compression/deflate/table_deflate.h>

namespace fm
{
    namespace
    {
        // DEFLATE n'accepte une table incomplète que si elle est vide ou contient un seul code, d'un bit
        EFileError BuildTable(HuffmanTable& table, std::span<const uint8_t> lengths)
        {
            const EFileError error = table.BuildFromLengths(lengths);
            if (error != EFileError::OK)
                return error;

            const bool is_allowed = table.IsComplete() || std::ranges::all_of(lengths, [](uint8_t length)
                                                                              { return length <= 1; });
            return is_allowed ? EFileError::OK : HANDLE_ERROR(EFileError::INVALID_FORMAT);
        }
    } // namespace

    Decoder_DEFLATE::Decoder_DEFLATE(std::span<const uint8_t> input) : m_input(input)
    {
    }

    EFileError Decoder_DEFLATE::Decode(std::vector<uint8_t>& output, uint64_t max_size)
    {
        output.clear();
        m_reader.Reset(m_input);
        m_maxSize       = max_size;
        m_consumedBytes = 0;

        bool is_final = false;
        while (is_final == false)
        {
            const EFileError error = DecodeBlock(output, is_final);
            if (error != EFileError::OK)
            {
                output.clear();
                return error;
            }
        }

        m_reader.AlignToByte();
        m_consumedBytes = m_reader.GetCurrentByteCount();
        return EFileError::OK;
    }

    uint64_t Decoder_DEFLATE::GetConsumedBytes() const
    {
        return m_consumedBytes;
    }

    EFileError Decoder_DEFLATE::DecodeBlock(std::vector<uint8_t>& output, bool& is_final)
    {
        is_final        = m_reader.ReadBit();
        const auto type = static_cast<EBlockType_DEFLATE>(m_reader.ReadBitsLSB(2));
        if (m_reader.HasOverflowed())
            return HANDLE_ERROR(EFileError::READ_ERROR);

        switch (type)
        {
            case EBlockType_DEFLATE::STORED:
                return DecodeStored(output);
            case EBlockType_DEFLATE::HUFFMAN_FIXED:
                return DecodeHuffman(output, Table_DEFLATE::GetFixedLiteralTable(), Table_DEFLATE::GetFixedDistanceTable());
            case EBlockType_DEFLATE::HUFFMAN_DYNAMIC:
            {
                HuffmanTable literal_table;
                HuffmanTable distance_table;
                const EFileError error = ReadDynamicTables(literal_table, distance_table);
                if (error != EFileError::OK)
                    return error;
                return DecodeHuffman(output, literal_table, distance_table);
            }
            default:
                return HANDLE_ERROR(EFileError::INVALID_FORMAT);
        }
    }

    EFileError Decoder_DEFLATE::DecodeStored(std::vector<uint8_t>& output)
    {
        m_reader.AlignToByte();
        const uint64_t size         = m_reader.ReadBitsLSB(16);
        const uint64_t size_inverse = m_reader.ReadBitsLSB(16); // contrôle : tous les bits de size inversés
        if (m_reader.HasOverflowed())
            return HANDLE_ERROR(EFileError::READ_ERROR);
        if ((size ^ 0xFFFF) != size_inverse)
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);
        if (size > m_maxSize - output.size())
            return HANDLE_ERROR(EFileError::OUT_OF_BOUNDS);

        const std::span<const uint8_t> data = m_reader.ReadBytes(size);
        if (m_reader.HasOverflowed())
            return HANDLE_ERROR(EFileError::READ_ERROR);
        output.insert(output.end(), data.begin(), data.end());
        return EFileError::OK;
    }

    EFileError Decoder_DEFLATE::DecodeHuffman(std::vector<uint8_t>& output, const HuffmanTable& literal_table, const HuffmanTable& distance_table)
    {
        while (true)
        {
            uint16_t symbol  = 0;
            EFileError error = literal_table.ReadSymbol(m_reader, symbol);
            if (error != EFileError::OK)
                return error;

            if (symbol == Table_DEFLATE::END_OF_BLOCK)
                return EFileError::OK;

            if (symbol < Table_DEFLATE::END_OF_BLOCK)
            {
                if (output.size() >= m_maxSize)
                    return HANDLE_ERROR(EFileError::OUT_OF_BOUNDS);
                output.push_back(static_cast<uint8_t>(symbol));
                continue;
            }

            error = DecodeCopy(output, symbol, distance_table);
            if (error != EFileError::OK)
                return error;
        }
    }

    EFileError Decoder_DEFLATE::DecodeCopy(std::vector<uint8_t>& output, uint16_t length_symbol, const HuffmanTable& distance_table)
    {
        const uint32_t length_index = length_symbol - Table_DEFLATE::FIRST_LENGTH_SYMBOL;
        if (length_index >= Table_DEFLATE::LENGTH_RANGES.size())
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);
        const Table_DEFLATE::Range& length_range = Table_DEFLATE::LENGTH_RANGES[length_index];
        const uint64_t length                    = length_range.base + m_reader.ReadBitsLSB(length_range.extraBitCount);

        uint16_t distance_symbol = 0;
        const EFileError error   = distance_table.ReadSymbol(m_reader, distance_symbol);
        if (error != EFileError::OK)
            return error;
        if (distance_symbol >= Table_DEFLATE::DISTANCE_RANGES.size())
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);
        const Table_DEFLATE::Range& distance_range = Table_DEFLATE::DISTANCE_RANGES[distance_symbol];
        const uint64_t distance                    = distance_range.base + m_reader.ReadBitsLSB(distance_range.extraBitCount);

        if (m_reader.HasOverflowed())
            return HANDLE_ERROR(EFileError::READ_ERROR);
        if (distance > output.size())
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);
        if (length > m_maxSize - output.size())
            return HANDLE_ERROR(EFileError::OUT_OF_BOUNDS);

        // Octet par octet : la copie peut chevaucher ce qu'elle est en train d'écrire
        const uint64_t start = output.size();
        output.resize(start + length);
        for (uint64_t i = start; i < start + length; ++i)
        {
            output[i] = output[i - distance];
        }
        return EFileError::OK;
    }

    EFileError Decoder_DEFLATE::ReadDynamicTables(HuffmanTable& literal_table, HuffmanTable& distance_table)
    {
        const uint64_t literal_count     = m_reader.ReadBitsLSB(5) + 257;
        const uint64_t distance_count    = m_reader.ReadBitsLSB(5) + 1;
        const uint64_t code_length_count = m_reader.ReadBitsLSB(4) + 4;
        if (literal_count > Table_DEFLATE::MAX_LITERAL_COUNT || distance_count > Table_DEFLATE::MAX_DISTANCE_COUNT)
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);

        // Première table : elle sert à lire les longueurs des deux autres
        std::array<uint8_t, Table_DEFLATE::MAX_CODE_LENGTH_COUNT> code_lengths{};
        for (uint64_t i = 0; i < code_length_count; ++i)
        {
            code_lengths[Table_DEFLATE::CODE_LENGTH_ORDER[i]] = static_cast<uint8_t>(m_reader.ReadBitsLSB(3));
        }

        if (m_reader.HasOverflowed())
            return HANDLE_ERROR(EFileError::READ_ERROR);

        HuffmanTable code_length_table;
        EFileError error = BuildTable(code_length_table, code_lengths);
        if (error != EFileError::OK)
            return error;

        // Les longueurs des deux tables se suivent : une répétition peut commencer dans l'une et finir dans l'autre
        std::array<uint8_t, Table_DEFLATE::MAX_LITERAL_COUNT + Table_DEFLATE::MAX_DISTANCE_COUNT> lengths{};
        const uint64_t total = literal_count + distance_count;
        uint64_t current     = 0;
        while (current < total)
        {
            uint16_t symbol = 0;
            error           = code_length_table.ReadSymbol(m_reader, symbol);
            if (error != EFileError::OK)
                return error;

            uint8_t value   = 0;
            uint64_t repeat = 1;
            if (symbol < 16) // une longueur
            {
                value = static_cast<uint8_t>(symbol);
            }
            else if (symbol == 16) // répète la précédente
            {
                if (current == 0)
                    return HANDLE_ERROR(EFileError::INVALID_FORMAT);
                value  = lengths[current - 1];
                repeat = 3 + m_reader.ReadBitsLSB(2);
            }
            else if (symbol == 17) // suite de zéros, courte
            {
                repeat = 3 + m_reader.ReadBitsLSB(3);
            }
            else // 18 : suite de zéros, longue
            {
                repeat = 11 + m_reader.ReadBitsLSB(7);
            }

            if (repeat > total - current)
                return HANDLE_ERROR(EFileError::INVALID_FORMAT);
            std::fill_n(lengths.begin() + current, repeat, value);
            current += repeat;
        }
        if (m_reader.HasOverflowed())
            return HANDLE_ERROR(EFileError::READ_ERROR);

        // Sans symbole de fin, le bloc ne pourrait jamais se terminer
        if (lengths[Table_DEFLATE::END_OF_BLOCK] == 0)
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);

        const std::span<const uint8_t> all_lengths(lengths.data(), total);
        error = BuildTable(literal_table, all_lengths.first(literal_count));
        if (error != EFileError::OK)
            return error;
        return BuildTable(distance_table, all_lengths.subspan(literal_count));
    }
} // namespace fm
