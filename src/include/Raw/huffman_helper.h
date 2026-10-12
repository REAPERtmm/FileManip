#pragma once

#include <cstdint>
#include <map>
#include <vector>
#include "Tool/bit_helper.h"

namespace fm {

    struct DynamicHuffmanCode {
        uint16_t symbol     = 0;
        uint16_t code        = 0;
        uint8_t bit_count   = 8;
    };

    struct HuffmanCodeBranch {
        uint8_t depth = 0;
        HuffmanCodeBranch* is_zero = nullptr;
        HuffmanCodeBranch* is_one = nullptr;
        DynamicHuffmanCode* eq = nullptr;

        void AppendToBranch(DynamicHuffmanCode* code);

        DynamicHuffmanCode* FindNext(BitReader& reader) const;

        void Clear();

        ~HuffmanCodeBranch();
    };

    class DynamicHuffmanCodeTable {
        HuffmanCodeBranch _branchRoot = {};
        std::vector<std::vector<DynamicHuffmanCode>> _huffmanCodeByBitCount = {};
        std::map<uint16_t, DynamicHuffmanCode*> _mappingSymbolToCode = {};
    public:
        DynamicHuffmanCodeTable() = default;
        void Build(DynamicHuffmanCode* codes, uint64_t count);
        void Drop();
        DynamicHuffmanCode* Next(BitReader& reader) const;
    };

    struct HuffmanCodeHelper {
        using ValueAndBitCount = std::pair<uint64_t, uint8_t>;

        static constexpr uint16_t ZLIB_MAX_BIT_LENGTH_LITERALS = 8;
        static constexpr uint16_t ZLIB_MAX_BIT_LENGTH_LENGTH = 5;
        static constexpr uint64_t HUFFMAN_CODE_END_SYMBOL = 256;

        static void MapSymbolToBaseAndExtra(uint16_t symbol, uint16_t &extra_bits, uint16_t &base_value);

        static uint16_t FixedHuffmanValueToSymbol(uint16_t value, BitReader& reader);
        static ValueAndBitCount FixedHuffmanSymbolToValueAndBitCount(uint16_t symbol);

        static void BuildDynamicHuffmanCodeTableWithOrder(const uint16_t* lengths, uint16_t count, DynamicHuffmanCodeTable* table, const uint16_t* order, uint16_t order_count);
        static void BuildDynamicHuffmanCodeTable(const uint16_t* lengths, uint16_t count, DynamicHuffmanCodeTable* table);

        static constexpr uint16_t SYMBOL_IN_ORDER[] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
        static constexpr uint16_t SYMBOL_IN_ORDER_COUNT = 19;
    };


} // fm