#include <compression/zlib_helper.h>

#include <helper/checksum_helper.h>

namespace fm
{
    void Helper_ZLIB::LiteralAndDistanceTable_ZLIB::Build(uint64_t c_literal, uint64_t c_distance,
                                                          DynamicHuffmanCodeTable& huffman_table, BitReader& reader)
    {
        m_literalCount  = c_literal;
        m_distanceCount = c_distance;
        mp_rawValues    = new uint16_t[m_literalCount + m_distanceCount];

        uint64_t current    = 0;
        uint64_t table_size = m_literalCount + m_distanceCount;
        while (current < table_size)
        {
            auto code = huffman_table.Next(reader);
            if (code == nullptr)
            {
                std::cerr << "Symbol Table was unable to find a corresponding Symbol !" << std::endl;
                return;
            }
            if (code->symbol <= 15)
            {
                Write(current++, code->symbol);
            }
            else if (code->symbol == 16)
            {
                uint16_t extra      = reader.ReadBitsLSB(2);
                uint16_t copy_count = 3 + extra;
                for (uint16_t i = 0; i < copy_count; ++i)
                {
                    Write(current + i, Read(current - 1));
                }
                current += copy_count;
            }
            else if (code->symbol == 17)
            {
                uint16_t extra      = reader.ReadBitsLSB(3);
                uint16_t zero_count = 3 + extra;
                for (uint16_t i = 0; i < zero_count; ++i)
                {
                    Write(current++, 0);
                }
            }
            else if (code->symbol == 18)
            {
                uint16_t extra      = reader.ReadBitsLSB(7);
                uint16_t zero_count = 11 + extra;
                for (uint16_t i = 0; i < zero_count; ++i)
                {
                    Write(current++, 0);
                }
            }
            else
            {
                std::cerr << "Found unknown symbol : " << code->symbol << std::endl;
                return;
            }
        }

        // Validation
        if (Read(256) == 0)
        {
            std::cerr << "No end of bloc !" << std::endl;
        }
    }

    uint16_t Helper_ZLIB::LiteralAndDistanceTable_ZLIB::ReadLiteral(uint64_t index) const
    {
        if (index >= m_literalCount)
            return 0;
        return mp_rawValues[index];
    }

    uint16_t Helper_ZLIB::LiteralAndDistanceTable_ZLIB::ReadDistance(uint64_t index) const
    {
        if (index >= m_distanceCount)
            return 0;
        return mp_rawValues[m_literalCount + index];
    }

    uint16_t* Helper_ZLIB::LiteralAndDistanceTable_ZLIB::LiteralData() const
    {
        return mp_rawValues;
    }

    uint16_t* Helper_ZLIB::LiteralAndDistanceTable_ZLIB::DistanceData() const
    {
        return mp_rawValues + m_literalCount;
    }

    uint64_t Helper_ZLIB::LiteralAndDistanceTable_ZLIB::LiteralCount() const
    {
        return m_literalCount;
    }

    uint64_t Helper_ZLIB::LiteralAndDistanceTable_ZLIB::DistanceCount() const
    {
        return m_distanceCount;
    }

    void Helper_ZLIB::Header_ZLIB::Build(uint8_t block_window_size, uint8_t level, bool use_dict, uint8_t dict0,
                                         uint8_t dict1, uint8_t dict2, uint8_t dict3)
    {
        block_window_size %= 8;
        cmf = COMPRESSION_METHOD_ZLIB_DEFLATE | block_window_size << 4;

        level %= 4;
        flg        = (use_dict ? 0b00100000 : 0) | level << 6;
        uint32_t v = (cmf * 256 + flg) % 31;
        flg |= 31 - v;

        dict[0] = dict0;
        dict[1] = dict1;
        dict[2] = dict2;
        dict[3] = dict3;
    }

    void Helper_ZLIB::Header_ZLIB::WriteInto(BitWriter& writer)
    {
        writer.WriteBitsLSB(cmf, 8);
        writer.WriteBitsLSB(flg, 8);

        if (flg & 0b00100000)
        {
            writer.WriteBitsLSB(dict[0], 8);
            writer.WriteBitsLSB(dict[1], 8);
            writer.WriteBitsLSB(dict[2], 8);
            writer.WriteBitsLSB(dict[3], 8);
        }
    }

    void Helper_ZLIB::LiteralAndDistanceTable_ZLIB::Write(uint64_t index, uint16_t value) const
    {
        if (value > 15)
        {
            std::cerr << "Adding a value out of range : " << value << " (should be in [0, 15])" << std::endl;
        }
        mp_rawValues[index] = value;
    }

    uint16_t Helper_ZLIB::LiteralAndDistanceTable_ZLIB::Read(uint64_t index) const
    {
        return mp_rawValues[index];
    }

    uint64_t Helper_ZLIB::DecompressZLIB(const uint8_t* data, uint64_t data_size, uint8_t** p_dest)
    {
        if (p_dest == nullptr)
        {
            std::cerr << "Destination is nullptr" << std::endl;
            return 0;
        }
        BitReader reader;
        reader.Reset(data);

        Header_ZLIB header{};

        header.cmf = data[0];
        header.flg = data[1];
        if (header.IsValid() == false)
        {
            std::cerr << "ZLIB compression header was corrupted !" << std::endl;
            return 0;
        }

        uint8_t compression_method = reader.ReadBitsLSB(4);
        if (compression_method != COMPRESSION_METHOD_ZLIB_DEFLATE)
        {
            std::cerr << "ZLIB compression method is invalid !" << std::endl;
            return 0;
        }
        reader.AdvanceBits(4); // compression info

        reader.AdvanceBits(5); // flag checksum
        uint8_t flag_dict = reader.ReadBitsLSB(1);
        reader.AdvanceBits(2); // flag level

        if (flag_dict)
        {
            header.dict[0] = reader.ReadBitsLSB(8);
            header.dict[1] = reader.ReadBitsLSB(8);
            header.dict[2] = reader.ReadBitsLSB(8);
            header.dict[3] = reader.ReadBitsLSB(8);
        }

        std::vector<uint8_t> output_stream{};
        do
        {
            DecompressedBlock_ZLIB block = DecodeBlockZLIB(&reader, output_stream);
            uint64_t previous_size       = output_stream.size();
            output_stream.resize(previous_size + block.decompressedData.size());
            std::memcpy(output_stream.data() + previous_size, block.decompressedData.data(),
                        block.decompressedData.size());

            if (block.final)
                break;
        } while (reader.GetCurrentByteCount() < data_size);

        reader.AlignToByte();
        uint32_t adler32;
        reader.Read<uint32_t>(adler32, EBitOrder::LSB_FIRST, EEndianness::BIG);
        uint32_t adler32_computed = ChecksumHelper::Adler32(output_stream.data(), output_stream.size());

        if (adler32_computed != adler32)
        {
            std::cerr << "ZLIB Adler32 does not match ! Got " << adler32_computed << " but expected " << adler32 << std::endl;
            return 0;
        }

        (*p_dest) = new uint8_t[output_stream.size()];
        std::memcpy(*p_dest, output_stream.data(), output_stream.size());
        return output_stream.size();
    }

    Helper_ZLIB::DecompressedBlock_ZLIB Helper_ZLIB::DecodeBlockZLIB(BitReader* reader, std::vector<uint8_t>& decoded)
    {
        DecompressedBlock_ZLIB block;

        block.final = reader->ReadBitsLSB(1);
        block.type  = static_cast<EDecompressedBlockType_ZLIB>(reader->ReadBitsLSB(2));

        if (block.type == EDecompressedBlockType_ZLIB::STORED)
        {
            std::cout << "Bloc Stored" << std::endl;
            DecodeBlockStoredZLIB(reader, &block);
        }
        else if (block.type == EDecompressedBlockType_ZLIB::HUFFMAN_FIXED)
        {
            std::cout << "Bloc Fixed Huffman" << std::endl;
            DecodeBlockFixedHuffman(reader, &block, decoded);
        }
        else if (block.type == EDecompressedBlockType_ZLIB::HUFFMAN_DYNAMIC)
        {
            std::cout << "Bloc Dynamic Huffman" << std::endl;
            DecodeBlockDynamicHuffman(reader, &block, decoded);
        }
        else
        {
            std::cerr << "Invalid bloc type !" << std::endl;
        }

        if (block.decompressedData.empty() == false)
        {
            std::cout << "Decrypted (" << block.decompressedData.size() << "): [";
            std::cout.write(BitHelper::PointerCast<const char>(block.decompressedData.data()),
                            static_cast<int64_t>(block.decompressedData.size()));
            std::cout << "]" << std::endl;
        }
        return block;
    }

    void Helper_ZLIB::DecodeBlockStoredZLIB(BitReader* reader, DecompressedBlock_ZLIB* block)
    {
        reader->AlignToByte();

        uint16_t data_size          = reader->ReadBitsLSB(16);
        uint16_t data_size_reversed = reader->ReadBitsLSB(16);

        if ((data_size ^ 0xFFFF) != data_size_reversed)
        {
            std::cerr << "Stored bloc length was corrupted !" << std::endl;
            return;
        }
        block->decompressedData.resize(data_size);
        memcpy(block->decompressedData.data(), reader->Data(), data_size);
        reader->AdvanceBytes(data_size);
    }

    void Helper_ZLIB::ReadSymbolFixedHuffman(uint16_t symbol, BitReader* reader, DecompressedBlock_ZLIB* block,
                                             const std::vector<uint8_t>& decoded)
    {
        uint16_t length          = ReadDataBySymbol(symbol, *reader);
        uint16_t distance_symbol = reader->ReadBitsMSB(5);
        uint16_t distance        = ReadDataBySymbol(distance_symbol, *reader);
        ReadCopy(reader, block, decoded, length, distance);
    }

    void Helper_ZLIB::ReadSymbolDynamicHuffman(uint16_t symbol, BitReader* reader, DecompressedBlock_ZLIB* block,
                                               const std::vector<uint8_t>& decoded,
                                               DynamicHuffmanCodeTable& distance_table)
    {
        uint16_t length            = ReadDataBySymbol(symbol, *reader);
        auto distance_huffman_code = distance_table.Next(*reader);
        if (distance_huffman_code == nullptr)
        {
            std::cerr << "Failed to decode distance huffman code !" << std::endl;
            return;
        }
        uint16_t distance = ReadDataBySymbol(distance_huffman_code->symbol, *reader);
        ReadCopy(reader, block, decoded, length, distance);
    }

    void Helper_ZLIB::ReadLiteral(uint8_t literal, BitReader* reader, DecompressedBlock_ZLIB* block)
    {
        block->decompressedData.push_back(literal);
    }

    void Helper_ZLIB::ReadCopy(BitReader* reader, DecompressedBlock_ZLIB* block, const std::vector<uint8_t>& decoded,
                               uint16_t length, uint16_t distance)
    {
        for (uint16_t i = 0; i < length; ++i)
        {
            uint8_t literal = GetLiteralBefore(distance, block, decoded);
            ReadLiteral(literal, reader, block);
        }
    }

    uint16_t Helper_ZLIB::ReadDataBySymbol(uint16_t symbol, BitReader& reader)
    {
        uint16_t extra_bit_count;
        uint16_t base_data;
        HuffmanCodeHelper::MapSymbolToBaseAndExtra(symbol, extra_bit_count, base_data);
        uint16_t extra_data = reader.ReadBitsLSB(extra_bit_count);
        return base_data + extra_data;
    }

    void Helper_ZLIB::DecodeBlockFixedHuffman(BitReader* reader, DecompressedBlock_ZLIB* block,
                                              const std::vector<uint8_t>& decoded)
    {
        block->decompressedData.reserve(64);

        while (true)
        {
            uint16_t symbol = reader->ReadBitsMSB(8);
            symbol          = HuffmanCodeHelper::FixedHuffmanValueToSymbol(symbol, *reader);

            if (symbol < 256)
            {
                ReadLiteral(symbol, reader, block);
            }
            if (symbol == 256)
            {
                break;
            }
            if (symbol > 256)
            {
                ReadSymbolFixedHuffman(symbol, reader, block, decoded);
            }
        }
    }

    void Helper_ZLIB::DecodeBlockDynamicHuffman(BitReader* reader, DecompressedBlock_ZLIB* block,
                                                const std::vector<uint8_t>& decoded)
    {
        block->decompressedData.reserve(64);

        uint16_t hlit  = reader->ReadBitsLSB(5) + 257;
        uint16_t hdist = reader->ReadBitsLSB(5) + 1;
        uint16_t hclen = reader->ReadBitsLSB(4) + 4;

        auto* raw_values = new uint16_t[hclen];
        for (uint16_t i = 0; i < hclen; ++i)
        {
            raw_values[i] = reader->ReadBitsLSB(3);
        }

        DynamicHuffmanCodeTable symbol_table;
        HuffmanCodeHelper::BuildDynamicHuffmanCodeTableWithOrder(raw_values, hclen, &symbol_table,
                                                                 HuffmanCodeHelper::SYMBOL_IN_ORDER,
                                                                 HuffmanCodeHelper::SYMBOL_IN_ORDER_COUNT);

        LiteralAndDistanceTable_ZLIB literal_and_distance_table;
        literal_and_distance_table.Build(hlit, hdist, symbol_table, *reader);

        DynamicHuffmanCodeTable distance_table;
        DynamicHuffmanCodeTable literal_table;
        HuffmanCodeHelper::BuildDynamicHuffmanCodeTable(literal_and_distance_table.DistanceData(),
                                                        literal_and_distance_table.DistanceCount(), &distance_table);
        HuffmanCodeHelper::BuildDynamicHuffmanCodeTable(literal_and_distance_table.LiteralData(),
                                                        literal_and_distance_table.LiteralCount(), &literal_table);

        while (true)
        {
            auto symbol_huffman_code = literal_table.Next(*reader);
            if (symbol_huffman_code == nullptr)
            {
                std::cerr << "Failed to decode symbol huffman code !" << std::endl;
                return;
            }

            if (symbol_huffman_code->symbol < 256)
            {
                ReadLiteral(symbol_huffman_code->symbol, reader, block);
            }
            else if (symbol_huffman_code->symbol == 256)
            {
                break;
            }
            else
            {
                ReadSymbolDynamicHuffman(symbol_huffman_code->symbol, reader, block, decoded, distance_table);
            }
        }
    }

    uint8_t Helper_ZLIB::GetLiteralBefore(uint64_t distance, DecompressedBlock_ZLIB* block,
                                          const std::vector<uint8_t>& decoded)
    {
        if (distance > block->decompressedData.size())
        {
            return decoded[decoded.size() + block->decompressedData.size() - distance];
        }
        return block->decompressedData[block->decompressedData.size() - distance];
    }


    uint64_t Helper_ZLIB::CompressZLIB(const uint8_t* data, uint64_t data_size, uint8_t** p_dest)
    {
        if (p_dest == nullptr)
        {
            std::cerr << "Destination is nullptr" << std::endl;
            return 0;
        }
        BitWriter writer;

        constexpr uint8_t DEFAULT_WINDOW_SIZE = 7;

        Header_ZLIB header;
        header.Build(DEFAULT_WINDOW_SIZE, 0, false);
        header.WriteInto(writer);

        // TODO: Sub Divide more efficiently
        uint64_t written = EncodeBlock(data, data_size, true, writer, EDecompressedBlockType_ZLIB::HUFFMAN_FIXED);
        if (written == 0)
        {
            std::cerr << "Failed to Write Bloc" << std::endl;
            return 0;
        }

        writer.AlignToByte();

        uint32_t adler32 = ChecksumHelper::Adler32(data, data_size);
        writer.Write<uint32_t>(adler32, EBitOrder::LSB_FIRST, EEndianness::BIG);

        (*p_dest) = new uint8_t[writer.BytesWritten()];
        std::memcpy(*p_dest, writer.Data(), writer.BytesWritten());
        return writer.BytesWritten();
    }

    uint64_t Helper_ZLIB::EncodeBlock(const uint8_t* block_data, uint64_t block_size, bool final, BitWriter& writer,
                                      EDecompressedBlockType_ZLIB type)
    {
        uint64_t start = writer.BitsWritten();

        writer.WriteBit(final);
        writer.WriteBitsLSB(static_cast<uint64_t>(type), 2);

        switch (type)
        {
            case EDecompressedBlockType_ZLIB::STORED:
                EncodeBlockStored(block_data, block_size, writer);
                break;
            case EDecompressedBlockType_ZLIB::HUFFMAN_FIXED:
            case EDecompressedBlockType_ZLIB::HUFFMAN_DYNAMIC:
                EncodeBlockFixedHuffman(block_data, block_size, writer);
                break;
            default:
                break;
        }

        uint64_t end     = writer.BitsWritten();
        uint64_t written = (end - start) / 8;
        if (written == 0)
        {
            writer.RewindBits(end - start);
            return 0;
        }
        return written;
    }

    void Helper_ZLIB::EncodeBlockStored(const uint8_t* block_data, uint64_t block_size, BitWriter& writer)
    {
        writer.AlignToByte();

        uint16_t len  = block_size;
        uint16_t nlen = len ^ 0xFFFF;

        writer.WriteBitsLSB(len, 16);
        writer.WriteBitsLSB(nlen, 16);

        for (uint64_t i = 0; i < block_size; ++i)
        {
            writer.WriteBitsLSB(block_data[i], 8);
        }
    }

    void Helper_ZLIB::EncodeBlockFixedHuffman(const uint8_t* block_data, uint64_t block_size, BitWriter& writer)
    {
        for (uint64_t i = 0; i < block_size; ++i)
        {
            HuffmanCodeHelper::ValueAndBitCount value_and_bit_count =
                HuffmanCodeHelper::FixedHuffmanSymbolToValueAndBitCount(block_data[i]);
            WriteValueFixedHuffman(value_and_bit_count, writer);
        }
        WriteValueFixedHuffman(
            HuffmanCodeHelper::FixedHuffmanSymbolToValueAndBitCount(HuffmanCodeHelper::HUFFMAN_CODE_END_SYMBOL),
            writer);
    }

    void Helper_ZLIB::WriteValueFixedHuffman(const HuffmanCodeHelper::ValueAndBitCount& value_and_bit_count,
                                             BitWriter& writer)
    {
        writer.WriteBitsMSB(value_and_bit_count.first, value_and_bit_count.second);
    }
} // namespace fm
