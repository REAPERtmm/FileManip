#include "../include/Raw/zlib_helper.h"

#include "Tool/checksum_helper.h"

namespace fm {
    void ZLIB_Helper::ZLIB_LiteralAndDistanceTable::Build(uint64_t c_literal, uint64_t c_distance, DynamicHuffmanCodeTable& huffman_table, BitReader &reader) {
        literal_count = c_literal;
        distance_count = c_distance;
        raw_values = new uint16_t[literal_count + distance_count];

        uint64_t current = 0;
        uint64_t table_size = literal_count + distance_count;
        while (current < table_size) {
            auto code = huffman_table.Next(reader);
            if (code == nullptr) {
                std::cerr << "Symbol Table was unable to find a corresponding Symbol !" << std::endl;
                return;
            }
            if (code->symbol <= 15) {
                Write(current++, code->symbol);
            }
            else if (code->symbol == 16) {
                uint16_t extra = reader.ReadBitsLSB(2);
                uint16_t copy_count = 3 + extra;
                for (uint16_t i = 0; i < copy_count; ++i) {
                    Write(current + i, Read(current - 1));
                }
                current += copy_count;
            }
            else if (code->symbol == 17) {
                uint16_t extra = reader.ReadBitsLSB(3);
                uint16_t zero_count = 3 + extra;
                for (uint16_t i = 0; i < zero_count; ++i) {
                    Write(current++, 0);
                }
            }
            else if (code->symbol == 18) {
                uint16_t extra = reader.ReadBitsLSB(7);
                uint16_t zero_count = 11 + extra;
                for (uint16_t i = 0; i < zero_count; ++i) {
                    Write(current++, 0);
                }
            }
            else {
                std::cerr << "Found unknown symbol : " << code->symbol << std::endl;
                return;
            }
        }

        // Validation
        if (Read(256) == 0) {
            std::cerr << "No end of bloc !" << std::endl;
        }
    }

    uint16_t ZLIB_Helper::ZLIB_LiteralAndDistanceTable::ReadLiteral(uint64_t index) const {
        if (index >= literal_count) return 0;
        return raw_values[index];
    }

    uint16_t ZLIB_Helper::ZLIB_LiteralAndDistanceTable::ReadDistance(uint64_t index) const {
        if (index >= distance_count) return 0;
        return raw_values[literal_count + index];
    }

    uint16_t * ZLIB_Helper::ZLIB_LiteralAndDistanceTable::LiteralData() const {
        return raw_values;
    }

    uint16_t * ZLIB_Helper::ZLIB_LiteralAndDistanceTable::DistanceData() const {
        return raw_values + literal_count;
    }

    uint64_t ZLIB_Helper::ZLIB_LiteralAndDistanceTable::LiteralCount() const {
        return literal_count;
    }

    uint64_t ZLIB_Helper::ZLIB_LiteralAndDistanceTable::DistanceCount() const {
        return distance_count;
    }

    void ZLIB_Helper::ZLIB_Header::Build(uint8_t bloc_window_size, uint8_t level, bool use_dict, uint8_t dict0, uint8_t dict1, uint8_t dict2, uint8_t dict3) {
        bloc_window_size %= 7;
        cmf = CompressionMethodZLIB_DEFLATE | bloc_window_size << 4;

        level %= 4;
        flg = (use_dict ? 0b00100000 : 0) | level << 6;
        uint32_t v = (cmf * 256 + flg) % 31;
        flg |= 31 - v;

        dict[0] = dict0;
        dict[1] = dict1;
        dict[2] = dict2;
        dict[3] = dict3;
    }

    void ZLIB_Helper::ZLIB_Header::WriteInto(BitWriter &writer) {
        writer.WriteBitsLSB(cmf, 8);
        writer.WriteBitsLSB(flg, 8);

        if (flg & 0b00100000) {
            writer.WriteBitsLSB(dict[0], 8);
            writer.WriteBitsLSB(dict[1], 8);
            writer.WriteBitsLSB(dict[2], 8);
            writer.WriteBitsLSB(dict[3], 8);
        }

    }

    void ZLIB_Helper::ZLIB_LiteralAndDistanceTable::Write(uint64_t index, uint16_t value) const {
        if (value > 15) {
            std::cerr << "Adding a value out of range : " << value << " (should be in [0, 15])" << std::endl;
        }
        raw_values[index] = value;
    }

    uint16_t ZLIB_Helper::ZLIB_LiteralAndDistanceTable::Read(uint64_t index) const {
        return raw_values[index];
    }

    uint64_t ZLIB_Helper::DecompressZLIB(const uint8_t *data, uint64_t data_size, uint8_t **p_dest) {
        if (p_dest == nullptr) {
            std::cerr << "Destination is nullptr" << std::endl;
            return 0;
        }
        BitReader reader;
        reader.Reset(data);

        ZLIB_Header header{};

        header.cmf = data[0];
        header.flg = data[1];
        if (header.IsValid() == false) {
            std::cerr << "ZLIB compression header was corrupted !" << std::endl;
            return 0;
        }

        uint8_t compression_method = reader.ReadBitsLSB(4);
        if (compression_method != CompressionMethodZLIB_DEFLATE) {
            std::cerr << "ZLIB compression method is invalid !" << std::endl;
            return 0;
        }
        reader.AdvanceBits(4); // compression info

        reader.AdvanceBits(5); // flag checksum
        uint8_t flag_dict = reader.ReadBitsLSB(1);
        reader.AdvanceBits(2); // flag level

        if (flag_dict) {
            header.dict[0] = reader.ReadBitsLSB(8);
            header.dict[1] = reader.ReadBitsLSB(8);
            header.dict[2] = reader.ReadBitsLSB(8);
            header.dict[3] = reader.ReadBitsLSB(8);
        }

        std::vector<uint8_t> output_stream{};
        do {
            ZLIB_DecompressedBloc bloc = DecodeBlocZLIB(&reader, output_stream);
            uint64_t previous_size = output_stream.size();
            output_stream.resize(previous_size + bloc.decompressed_data.size());
            std::memcpy(output_stream.data() + previous_size, bloc.decompressed_data.data(), bloc.decompressed_data.size());

            if (bloc.final) break;
        } while (reader.GetCurrentByteCount() < data_size);

        reader.AlignToByte();
        uint32_t adler32;
        reader.Read<uint32_t>(adler32, BitOrder::LSB_FIRST, Endianess::BIG_ENDIAN);
        uint32_t adler32_computed = ChecksumHelper::Adler32(output_stream.data(), output_stream.size());

        if (adler32_computed != adler32) {
            std::cerr << "ZLIB Adler32 does not match ! Got " << adler32_computed << " but expected " << adler32 << std::endl;
            return 0;
        }

        (*p_dest) = new uint8_t[output_stream.size()];
        std::memcpy(*p_dest, output_stream.data(), output_stream.size());
        return output_stream.size();
    }

    ZLIB_Helper::ZLIB_DecompressedBloc ZLIB_Helper::DecodeBlocZLIB(BitReader *reader, std::vector<uint8_t>& decoded)  {
        ZLIB_DecompressedBloc bloc;

        bloc.final = reader->ReadBitsLSB(1);
        bloc.type = static_cast<ZLIB_DecompressedBlocType>(reader->ReadBitsLSB(2));

        if (bloc.type == ZLIB_DecompressedBlocType::STORED) {
            std::cout << "Bloc Stored" << std::endl;
            DecodeBlocStoredZLIB(reader, &bloc);
        }
        else if (bloc.type == ZLIB_DecompressedBlocType::HUFFMAN_FIXED) {
            std::cout << "Bloc Fixed Huffman" << std::endl;
            DecodeBlocFixedHuffman(reader, &bloc, decoded);
        }
        else if (bloc.type == ZLIB_DecompressedBlocType::HUFFMAN_DYNAMIC) {
            std::cout << "Bloc Dynamic Huffman" << std::endl;
            DecodeBlocDynamicHuffman(reader, &bloc, decoded);
        }
        else {
            std::cerr << "Invalid bloc type !" << std::endl;
        }

        if (bloc.decompressed_data.empty() == false) {
            std::cout << "Decrypted (" << bloc.decompressed_data.size() << "): [";
            std::cout.write(BitHelper::PointerCast<const char>(bloc.decompressed_data.data()), static_cast<int64_t>(bloc.decompressed_data.size()));
            std::cout << "]" << std::endl;
        }
        return bloc;
    }

    void ZLIB_Helper::DecodeBlocStoredZLIB(BitReader *reader, ZLIB_DecompressedBloc *bloc) {
        reader->AlignToByte();

        uint16_t data_size = reader->ReadBitsLSB(16);
        uint16_t data_size_reversed = reader->ReadBitsLSB(16);

        if ((data_size ^ 0xFFFF) != data_size_reversed) {
            std::cerr << "Stored bloc length was corrupted !" << std::endl;
            return;
        }
        bloc->decompressed_data.resize(data_size);
        memcpy(bloc->decompressed_data.data(), reader->Data(), data_size);
        reader->AdvanceBytes(data_size);
    }

    void ZLIB_Helper::ReadSymbolFixedHuffman(uint16_t symbol, BitReader *reader, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t> &decoded) {
        uint16_t length = ReadDataBySymbol(symbol, *reader);
        uint16_t distance_symbol = reader->ReadBitsMSB(5);
        uint16_t distance = ReadDataBySymbol(distance_symbol, *reader);
        ReadCopy(reader, bloc, decoded, length, distance);
    }

    void ZLIB_Helper::ReadSymbolDynamicHuffman(uint16_t symbol, BitReader *reader, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t> &decoded, DynamicHuffmanCodeTable& distance_table) {
        uint16_t length = ReadDataBySymbol(symbol, *reader);
        auto distance_huffman_code = distance_table.Next(*reader);
        if (distance_huffman_code == nullptr) {
            std::cerr << "Failed to decode distance huffman code !" << std::endl;
            return;
        }
        uint16_t distance = ReadDataBySymbol(distance_huffman_code->symbol, *reader);
        ReadCopy(reader, bloc, decoded, length, distance);
    }

    void ZLIB_Helper::ReadLiteral(uint8_t literal, BitReader *reader, ZLIB_DecompressedBloc *bloc) {
        bloc->decompressed_data.push_back(literal);
    }

    void ZLIB_Helper::ReadCopy(BitReader *reader, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t>& decoded, uint16_t length, uint16_t distance) {
        for (uint16_t i = 0; i < length; ++i) {
            uint8_t literal = GetLiteralBefore(distance, bloc, decoded);
            ReadLiteral(literal, reader, bloc);
        }
    }

    uint16_t ZLIB_Helper::ReadDataBySymbol(uint16_t symbol, BitReader &reader) {
        uint16_t extra_bit_count;
        uint16_t base_data;
        HuffmanCodeHelper::MapSymbolToBaseAndExtra(symbol, extra_bit_count, base_data);
        uint16_t extra_data = reader.ReadBitsLSB(extra_bit_count);
        return base_data + extra_data;
    }

    void ZLIB_Helper::DecodeBlocFixedHuffman(BitReader *reader, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t>& decoded) {
        bloc->decompressed_data.reserve(64);

        while (true) {
            uint16_t symbol = reader->ReadBitsMSB(8);
            symbol = HuffmanCodeHelper::FixedHuffmanValueToSymbol(symbol, *reader);

            if (symbol < 256) {
                ReadLiteral(symbol, reader, bloc);
            }
            if (symbol == 256) {
                break;
            }
            if (symbol > 256) {
                ReadSymbolFixedHuffman(symbol, reader, bloc, decoded);
            }

        }
    }

    void ZLIB_Helper::DecodeBlocDynamicHuffman(BitReader *reader, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t>& decoded) {
        bloc->decompressed_data.reserve(64);

        uint16_t HLIT = reader->ReadBitsLSB(5) + 257;
        uint16_t HDIST = reader->ReadBitsLSB(5) + 1;
        uint16_t HCLEN = reader->ReadBitsLSB(4) + 4;

        auto* raw_values = new uint16_t[HCLEN];
        for (uint16_t i = 0; i < HCLEN; ++i) {
            raw_values[i] = reader->ReadBitsLSB(3);
        }

        DynamicHuffmanCodeTable symbol_table;
        HuffmanCodeHelper::BuildDynamicHuffmanCodeTableWithOrder(raw_values, HCLEN, &symbol_table, HuffmanCodeHelper::SYMBOL_IN_ORDER, HuffmanCodeHelper::SYMBOL_IN_ORDER_COUNT);

        ZLIB_LiteralAndDistanceTable literal_and_distance_table;
        literal_and_distance_table.Build(HLIT, HDIST, symbol_table, *reader);

        DynamicHuffmanCodeTable distance_table;
        DynamicHuffmanCodeTable literal_table;
        HuffmanCodeHelper::BuildDynamicHuffmanCodeTable(literal_and_distance_table.DistanceData(), literal_and_distance_table.DistanceCount(), &distance_table);
        HuffmanCodeHelper::BuildDynamicHuffmanCodeTable(literal_and_distance_table.LiteralData(), literal_and_distance_table.LiteralCount(), &literal_table);

        while (true) {
            auto symbol_huffman_code = literal_table.Next(*reader);
            if (symbol_huffman_code == nullptr) {
                std::cerr << "Failed to decode symbol huffman code !" << std::endl;
                return;
            }

            if (symbol_huffman_code->symbol < 256) {
                ReadLiteral(symbol_huffman_code->symbol, reader, bloc);
            }
            else if (symbol_huffman_code->symbol == 256) {
                break;
            }
            else {
                ReadSymbolDynamicHuffman(symbol_huffman_code->symbol, reader, bloc, decoded, distance_table);
            }
        }
    }

    uint8_t ZLIB_Helper::GetLiteralBefore(uint64_t distance, ZLIB_DecompressedBloc *bloc, const std::vector<uint8_t> &decoded) {
        if (distance > bloc->decompressed_data.size()) {
            return decoded[decoded.size() + bloc->decompressed_data.size() - distance];
        }
        return bloc->decompressed_data[bloc->decompressed_data.size() - distance];
    }


    uint64_t ZLIB_Helper::CompressZLIB(const uint8_t *data, uint64_t data_size, uint8_t **p_dest) {
        if (p_dest == nullptr) {
            std::cerr << "Destination is nullptr" << std::endl;
            return 0;
        }
        BitWriter writer;

        constexpr uint8_t DEFAULT_WINDOW_SIZE = 7;

        ZLIB_Header header;
        header.Build(DEFAULT_WINDOW_SIZE, 0, false);
        header.WriteInto(writer);

        // TODO : Sub Divide more efficiently
        uint64_t written = EncodeBloc(data, data_size, true, writer, ZLIB_DecompressedBlocType::HUFFMAN_FIXED);
        if (written == 0) {
            std::cerr << "Failed to Write Bloc" << std::endl;
            return 0;
        }

        writer.AlignToByte();

        uint32_t adler32 = ChecksumHelper::Adler32(data, data_size);
        writer.Write<uint32_t>(adler32, BitOrder::LSB_FIRST, Endianess::BIG_ENDIAN);

        (*p_dest) = new uint8_t[writer.BytesWritten()];
        std::memcpy(*p_dest, writer.Data(), writer.BytesWritten());
        return writer.BytesWritten();
    }

    uint64_t ZLIB_Helper::EncodeBloc(const uint8_t *bloc_data, uint64_t bloc_size, bool final, BitWriter &writer, ZLIB_DecompressedBlocType type) {

        uint64_t start = writer.BitsWritten();

        writer.WriteBit(final);
        writer.WriteBitsLSB(static_cast<uint64_t>(type), 2);

        switch (type) {
            case ZLIB_DecompressedBlocType::STORED:
                EncodeBlocStored(bloc_data, bloc_size, writer);
                break;
            case ZLIB_DecompressedBlocType::HUFFMAN_FIXED:
            case ZLIB_DecompressedBlocType::HUFFMAN_DYNAMIC:
                EncodeBlocFixedHuffman(bloc_data, bloc_size, writer);
                break;
            default: break;
        }

        uint64_t end = writer.BitsWritten();
        uint64_t written = (end - start) / 8;
        if (written == 0) {
            writer.RewindBits(end - start);
            return 0;
        }
        return written;
    }

    void ZLIB_Helper::EncodeBlocStored(const uint8_t *bloc_data, uint64_t bloc_size, BitWriter &writer) {
        writer.AlignToByte();

        uint16_t LEN = bloc_size;
        uint16_t NLEN = LEN ^ 0xFFFF;

        writer.WriteBitsLSB(LEN, 16);
        writer.WriteBitsLSB(NLEN, 16);

        for (uint64_t i = 0; i < bloc_size; ++i) {
            writer.WriteBitsLSB(bloc_data[i], 8);
        }
    }

    void ZLIB_Helper::EncodeBlocFixedHuffman(const uint8_t *bloc_data, uint64_t bloc_size, BitWriter &writer) {
        for (uint64_t i = 0; i < bloc_size; ++i) {
            HuffmanCodeHelper::ValueAndBitCount value_and_bit_count = HuffmanCodeHelper::FixedHuffmanSymbolToValueAndBitCount(bloc_data[i]);
            WriteValueFixedHuffman(value_and_bit_count, writer);
        }
        WriteValueFixedHuffman(HuffmanCodeHelper::FixedHuffmanSymbolToValueAndBitCount(HuffmanCodeHelper::HUFFMAN_CODE_END_SYMBOL), writer);
    }

    void ZLIB_Helper::WriteValueFixedHuffman(const HuffmanCodeHelper::ValueAndBitCount &value_and_bit_count, BitWriter &writer) {
        writer.WriteBitsMSB(value_and_bit_count.first, value_and_bit_count.second);
    }

} // fm