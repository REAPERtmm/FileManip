#include <compression/huffman_helper.h>

namespace fm
{
    void HuffmanCodeBranch::AppendToBranch(DynamicHuffmanCode* code)
    {
        if (depth == code->bitCount)
        {
            pEq = code;
            return;
        }

        uint8_t current_bit = (code->code >> (code->bitCount - depth - 1)) & 1;
        if (current_bit)
        {
            if (pIsOne == nullptr)
            {
                pIsOne        = new HuffmanCodeBranch();
                pIsOne->depth = depth + 1;
            }
            pIsOne->AppendToBranch(code);
        }
        else
        {
            if (pIsZero == nullptr)
            {
                pIsZero        = new HuffmanCodeBranch();
                pIsZero->depth = depth + 1;
            }
            pIsZero->AppendToBranch(code);
        }
    }

    DynamicHuffmanCode* HuffmanCodeBranch::FindNext(BitReader& reader) const
    {
        if (pEq != nullptr)
        {
            return pEq;
        }
        uint8_t bit = reader.ReadBitsMSB(1);

        if (bit && pIsOne != nullptr)
        {
            return pIsOne->FindNext(reader);
        }
        if (!bit && pIsZero != nullptr)
        {
            return pIsZero->FindNext(reader);
        }
        return nullptr;
    }

    void HuffmanCodeBranch::Clear()
    {
        pEq = nullptr;
        if (pIsOne != nullptr)
        {
            delete pIsOne;
            pIsOne = nullptr;
        }
        if (pIsZero != nullptr)
        {
            delete pIsZero;
            pIsZero = nullptr;
        }
    }

    HuffmanCodeBranch::~HuffmanCodeBranch()
    {
        Clear();
    }


    void DynamicHuffmanCodeTable::Build(DynamicHuffmanCode* codes, uint64_t count)
    {
        uint64_t max_length = 0;
        for (uint64_t i = 0; i < count; ++i)
        {
            if (codes[i].bitCount > max_length)
                max_length = codes[i].bitCount;
        }
        m_huffmanCodeByBitCount.resize(max_length);
        for (uint64_t i = 0; i < count; ++i)
        {
            const DynamicHuffmanCode& current    = codes[i];
            std::vector<DynamicHuffmanCode>& ref = m_huffmanCodeByBitCount[current.bitCount - 1];

            DynamicHuffmanCode* inserted = nullptr;
            for (auto it = ref.begin(); it != ref.end(); ++it)
            {
                if (it->code > current.code)
                {
                    inserted = &ref.insert(it, current).operator*();
                    break;
                }
            }
            if (inserted == nullptr)
            {
                ref.emplace_back(current);
            }
        }

        for (auto& elt : m_huffmanCodeByBitCount)
        {
            for (auto& code : elt)
            {
                m_mappingSymbolToCode.emplace(code.symbol, &code);
                m_branchRoot.AppendToBranch(&code);
            }
        }
    }

    void DynamicHuffmanCodeTable::Drop()
    {
        for (auto& elt : m_huffmanCodeByBitCount)
        {
            elt.clear();
        }
        m_huffmanCodeByBitCount.clear();
        m_mappingSymbolToCode.clear();
        m_branchRoot.Clear();
    }

    DynamicHuffmanCode* DynamicHuffmanCodeTable::Next(BitReader& reader) const
    {
        return m_branchRoot.FindNext(reader);
    }

    void HuffmanCodeHelper::MapSymbolToBaseAndExtra(uint16_t symbol, uint16_t& extra_bits, uint16_t& base_value)
    {
        static const std::map<uint16_t, std::pair<uint16_t, uint16_t>> MAPPER{
            // Distances :
            { 0, { 0, 1 } },
            { 1, { 0, 2 } },
            { 2, { 0, 3 } },
            { 3, { 0, 4 } },
            { 4, { 1, 5 } },
            { 5, { 1, 7 } },
            { 6, { 2, 9 } },
            { 7, { 2, 13 } },
            { 8, { 3, 17 } },
            { 9, { 3, 25 } },
            { 10, { 4, 33 } },
            { 11, { 4, 49 } },
            { 12, { 5, 65 } },
            { 13, { 5, 97 } },
            { 14, { 6, 129 } },
            { 15, { 6, 193 } },
            { 16, { 7, 257 } },
            { 17, { 7, 385 } },
            { 18, { 8, 513 } },
            { 19, { 8, 769 } },
            { 20, { 9, 1025 } },
            { 21, { 9, 1537 } },
            { 22, { 10, 2049 } },
            { 23, { 10, 3073 } },
            { 24, { 11, 4097 } },
            { 25, { 11, 6145 } },
            { 26, { 12, 8193 } },
            { 27, { 12, 12289 } },
            { 28, { 13, 16385 } },
            { 29, { 13, 24577 } },

            // Lengths :
            { 257, { 0, 3 } },
            { 258, { 0, 4 } },
            { 259, { 0, 5 } },
            { 260, { 0, 6 } },
            { 261, { 0, 7 } },
            { 262, { 0, 8 } },
            { 263, { 0, 9 } },
            { 264, { 0, 10 } },
            { 265, { 1, 11 } },
            { 266, { 1, 13 } },
            { 267, { 1, 15 } },
            { 268, { 1, 17 } },
            { 269, { 2, 19 } },
            { 270, { 2, 23 } },
            { 271, { 2, 27 } },
            { 272, { 2, 31 } },
            { 273, { 3, 35 } },
            { 274, { 3, 43 } },
            { 275, { 3, 51 } },
            { 276, { 3, 59 } },
            { 277, { 4, 67 } },
            { 278, { 4, 83 } },
            { 279, { 4, 99 } },
            { 280, { 4, 115 } },
            { 281, { 5, 131 } },
            { 282, { 5, 163 } },
            { 283, { 5, 195 } },
            { 284, { 5, 227 } },
            { 285, { 0, 258 } }
        };

        auto it = MAPPER.find(symbol);
        if (it != MAPPER.end())
        {
            extra_bits = it->second.first;
            base_value = it->second.second;
        }
        else
        {
            extra_bits = 0;
            base_value = 0;
        }
    }

    uint16_t HuffmanCodeHelper::FixedHuffmanValueToSymbol(uint16_t value, BitReader& reader)
    {
        if (value < 48)
        {
            value >>= 1;
            reader.RewindBits(1);
            value = value + 256;
        }
        else if (value <= 191)
        {
            value = value - 48;
        }
        else if (value <= 199)
        {
            value = 280 + (value - 192);
        }
        else
        {
            uint8_t bit = reader.ReadBit();
            value <<= 1;
            value |= bit;
            value = 144 + (value - 400);
        }
        return value;
    }

    HuffmanCodeHelper::ValueAndBitCount HuffmanCodeHelper::FixedHuffmanSymbolToValueAndBitCount(uint16_t symbol)
    {
        if (symbol <= 143)
        {
            return { 0x30 + symbol, 8 };
        }
        if (symbol <= 255)
        {
            return { 0x190 + (symbol - 144), 9 };
        }
        if (symbol <= 279)
        {
            return { symbol - 256, 7 };
        }
        if (symbol <= 287)
        {
            return { 0xC0 + (symbol - 280), 8 };
        }
        return { 0, 7 }; // Default : END OF BLOC
    }

    void HuffmanCodeHelper::BuildDynamicHuffmanCodeTableWithOrder(const uint16_t* lengths, uint16_t count,
                                                                  DynamicHuffmanCodeTable* table, const uint16_t* order,
                                                                  uint16_t order_count)
    {
        uint16_t max_length     = 0;
        auto* lengths_by_symbol = new uint16_t[order_count];
        for (uint16_t i = 0; i < order_count; ++i)
        {
            if (i >= count)
            {
                lengths_by_symbol[order[i]] = 0;
                continue;
            }
            if (lengths[i] > max_length)
                max_length = lengths[i];
            lengths_by_symbol[order[i]] = lengths[i];
        }

        if (max_length == 0)
        {
            return;
        }

        auto* count_by_length = new uint16_t[max_length]{};
        for (uint16_t i = 0; i < order_count; ++i)
        {
            if (lengths_by_symbol[i] == 0)
                continue;
            count_by_length[lengths_by_symbol[i] - 1]++;
        }

        auto* next_codes = new uint16_t[max_length]{};
        next_codes[0]    = 0;
        for (uint16_t i = 1; i < max_length; ++i)
        {
            next_codes[i] = (next_codes[i - 1] + count_by_length[i - 1]) * 2;
        }

        auto final_codes = std::vector<DynamicHuffmanCode>();
        for (uint16_t symbol = 0; symbol < order_count; ++symbol)
        {
            uint16_t length = lengths_by_symbol[symbol];
            if (length == 0)
            {
                continue;
            }
            DynamicHuffmanCode code;
            code.symbol   = symbol;
            code.bitCount = length;
            code.code     = next_codes[length - 1]++;
            final_codes.push_back(code);
        }

        delete[] lengths_by_symbol;
        delete[] count_by_length;
        delete[] next_codes;

        table->Build(final_codes.data(), final_codes.size());
    }

    void HuffmanCodeHelper::BuildDynamicHuffmanCodeTable(const uint16_t* lengths, uint16_t count,
                                                         DynamicHuffmanCodeTable* table)
    {
        auto* order = new uint16_t[count];
        for (uint16_t i = 0; i < count; ++i)
        {
            order[i] = i;
        }
        BuildDynamicHuffmanCodeTableWithOrder(lengths, count, table, order, count);
        delete[] order;
    }
} // namespace fm
