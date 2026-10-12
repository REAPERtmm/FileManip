#pragma once

#include <cstdint>
#include <vector>

#include "huffman_helper.h"

namespace fm {

    struct ZLIB_Helper {
        static constexpr uint8_t CompressionMethodZLIB_DEFLATE = 0b1000;


        enum class ZLIB_DecompressedBlocType : uint8_t {
            STORED = 0b00,
            HUFFMAN_FIXED = 0b01,
            HUFFMAN_DYNAMIC = 0b10
        };

        struct ZLIB_Header{
            uint8_t cmf = 0;
            uint8_t flg = 0;
            uint8_t dict[4] {};

             [[nodiscard]] bool IsValid() const {
                return (static_cast<uint16_t>(cmf) * 256 + static_cast<uint16_t>(flg)) % 31 == 0;
            }

            void Build(uint8_t bloc_window_size, uint8_t level, bool use_dict, uint8_t dict0 = 0, uint8_t dict1 = 0, uint8_t dict2 = 0, uint8_t dict3 = 0);
            void WriteInto(BitWriter& writer);
        };

        struct ZLIB_DecompressedBloc {
            uint8_t final;
            ZLIB_DecompressedBlocType type;
            std::vector<uint8_t> decompressed_data;
        };

        class ZLIB_LiteralAndDistanceTable {
            uint64_t literal_count      = 0;
            uint64_t distance_count     = 0;
            uint16_t* raw_values     = nullptr;

            void Write(uint64_t index, uint16_t value) const;
            [[nodiscard]] uint16_t Read(uint64_t index) const;
        public:
            void Build(uint64_t c_literal, uint64_t c_distance, DynamicHuffmanCodeTable& huffman_table, BitReader& reader);

            [[nodiscard]] uint16_t ReadLiteral(uint64_t index) const;
            [[nodiscard]] uint16_t ReadDistance(uint64_t index) const;

            [[nodiscard]] uint16_t* LiteralData() const;
            [[nodiscard]] uint16_t* DistanceData() const;

            [[nodiscard]] uint64_t LiteralCount() const;
            [[nodiscard]] uint64_t DistanceCount() const;
        };

        // Decompress
        static uint64_t DecompressZLIB(const uint8_t *data, uint64_t data_size, uint8_t **p_dest);

        static ZLIB_DecompressedBloc DecodeBlocZLIB(BitReader *reader, std::vector<uint8_t>& decoded);

        static uint8_t GetLiteralBefore(uint64_t distance, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t>& decoded);

        // Stored
        static void DecodeBlocStoredZLIB(BitReader *reader, ZLIB_DecompressedBloc *bloc);

        // Huffman
        static void DecodeBlocFixedHuffman(BitReader *reader, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t>& decoded);
        static void DecodeBlocDynamicHuffman(BitReader *reader, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t>& decoded);

        static void ReadSymbolFixedHuffman(uint16_t symbol, BitReader *reader, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t> &decoded);
        static void ReadSymbolDynamicHuffman(uint16_t symbol, BitReader *reader, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t> &decoded, DynamicHuffmanCodeTable& distance_table);

        static void ReadLiteral(uint8_t literal, BitReader *reader, ZLIB_DecompressedBloc *bloc);

        static void ReadCopy(BitReader *reader, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t> &decoded, uint16_t length, uint16_t distance);

        static uint16_t ReadDataBySymbol(uint16_t symbol, BitReader& reader);

        // Compress
        static uint64_t CompressZLIB(const uint8_t* data, uint64_t data_size, uint8_t** p_dest);

        static uint64_t EncodeBloc(const uint8_t *bloc_data, uint64_t bloc_size, bool final, BitWriter &writer, ZLIB_DecompressedBlocType type);

        static void EncodeBlocStored(const uint8_t *bloc_data, uint64_t bloc_size, BitWriter &writer);

        static void EncodeBlocFixedHuffman(const uint8_t *bloc_data, uint64_t bloc_size, BitWriter &writer);

        static void WriteValueFixedHuffman(const HuffmanCodeHelper::ValueAndBitCount& value_and_bit_count, BitWriter& writer);
    };

} // fm