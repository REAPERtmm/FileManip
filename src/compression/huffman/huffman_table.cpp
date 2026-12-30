#include <compression/huffman/huffman_table.h>

namespace fm
{
    void HuffmanTable::Clear()
    {
        m_codes.clear();
        m_nodes.clear();
        m_codeIndexBySymbol.clear();
        m_isComplete = false;
    }

    bool HuffmanTable::Insert(int32_t code_index)
    {
        const HuffmanCode& code = m_codes[code_index];
        int32_t current         = 0;
        for (uint8_t i = 0; i < code.bitCount; ++i)
        {
            if (m_nodes[current].codeIndex != NONE)
                return false; // un code plus court est le début de celui-ci

            const uint32_t bit = code.code >> (code.bitCount - 1 - i) & 1;
            if (m_nodes[current].children[bit] == NONE)
            {
                m_nodes[current].children[bit] = static_cast<int32_t>(m_nodes.size());
                m_nodes.emplace_back();
            }
            current = m_nodes[current].children[bit];
        }

        Node& leaf = m_nodes[current];
        if (leaf.codeIndex != NONE || leaf.children[0] != NONE || leaf.children[1] != NONE)
            return false; // code en double, ou début d'un code plus long
        leaf.codeIndex = code_index;
        return true;
    }

    EFileError HuffmanTable::BuildFromCodes(std::span<const HuffmanCode> codes)
    {
        Clear();
        if (codes.empty())
            return EFileError::OK;

        m_codes.assign(codes.begin(), codes.end());
        m_nodes.emplace_back();
        for (int32_t i = 0; i < static_cast<int32_t>(m_codes.size()); ++i)
        {
            const HuffmanCode& code = m_codes[i];
            if (code.symbol >= m_codeIndexBySymbol.size())
                m_codeIndexBySymbol.resize(code.symbol + 1, NONE);

            const bool is_valid = code.bitCount <= MAX_BIT_COUNT &&
                                  static_cast<uint64_t>(code.code) >> code.bitCount == 0 &&
                                  m_codeIndexBySymbol[code.symbol] == NONE;
            if (is_valid == false || Insert(i) == false)
            {
                Clear();
                return HANDLE_ERROR(EFileError::INVALID_FORMAT);
            }
            m_codeIndexBySymbol[code.symbol] = i;
        }

        m_isComplete = true;
        for (const Node& node : m_nodes)
        {
            if (node.codeIndex == NONE && (node.children[0] == NONE || node.children[1] == NONE))
                m_isComplete = false;
        }
        return EFileError::OK;
    }

    EFileError HuffmanTable::BuildFromLengths(std::span<const uint8_t> lengths)
    {
        Clear();
        if (lengths.size() > UINT16_MAX + 1)
            return HANDLE_ERROR(EFileError::INVALID_ARG);

        std::array<uint32_t, MAX_BIT_COUNT + 1> count_by_length{};
        for (const uint8_t length : lengths)
        {
            if (length > MAX_BIT_COUNT)
                return HANDLE_ERROR(EFileError::INVALID_FORMAT);
            if (length > 0)
                count_by_length[length]++;
        }

        // Codes canoniques : à longueur égale ils se suivent, et les plus courts passent en premier
        std::array<uint64_t, MAX_BIT_COUNT + 1> next_code{};
        for (uint8_t length = 1; length <= MAX_BIT_COUNT; ++length)
        {
            next_code[length] = (next_code[length - 1] + count_by_length[length - 1]) << 1;
            if (next_code[length] + count_by_length[length] > 1ull << length)
                return HANDLE_ERROR(EFileError::INVALID_FORMAT); // trop de codes pour ces longueurs
        }

        std::vector<HuffmanCode> codes;
        codes.reserve(lengths.size());
        for (uint64_t symbol = 0; symbol < lengths.size(); ++symbol)
        {
            const uint8_t length = lengths[symbol];
            if (length > 0)
                codes.push_back({ static_cast<uint32_t>(next_code[length]++), length, static_cast<uint16_t>(symbol) });
        }
        return BuildFromCodes(codes);
    }

    bool HuffmanTable::IsEmpty() const
    {
        return m_codes.empty();
    }

    bool HuffmanTable::IsComplete() const
    {
        return m_isComplete;
    }

    EFileError HuffmanTable::ReadSymbol(BitReader& reader, uint16_t& symbol) const
    {
        if (IsEmpty())
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);

        int32_t current = 0;
        while (m_nodes[current].codeIndex == NONE)
        {
            current = m_nodes[current].children[reader.ReadBit()];
            if (reader.HasOverflowed())
                return HANDLE_ERROR(EFileError::READ_ERROR);
            if (current == NONE)
                return HANDLE_ERROR(EFileError::INVALID_FORMAT);
        }
        symbol = m_codes[m_nodes[current].codeIndex].symbol;
        return EFileError::OK;
    }

    EFileError HuffmanTable::WriteSymbol(BitWriter& writer, uint16_t symbol) const
    {
        if (symbol >= m_codeIndexBySymbol.size() || m_codeIndexBySymbol[symbol] == NONE)
            return HANDLE_ERROR(EFileError::INVALID_ARG);

        const HuffmanCode& code = m_codes[m_codeIndexBySymbol[symbol]];
        writer.WriteBitsMSB(code.code, code.bitCount);
        return EFileError::OK;
    }
} // namespace fm
