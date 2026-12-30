#include <image/jpeg/segment_jpeg.h>

#include <helper/bit_helper.h>
#include <image/jpeg/header_jpeg.h>

namespace fm
{
    uint64_t Segment_DHT::Read(BaseFile& file, uint64_t start)
    {
        length = ReadSegmentLength(file, start);

        uint64_t readed = 2;
        while (readed < length)
        {
            huffmanTables.push_back({});
            HuffmanTable_JPEG& huffman_table = huffmanTables.back();
            file.Read(&huffman_table, 17, start + readed);
            huffman_table.numValues = 0;
            for (const uint8_t i : huffman_table.numHuffmanCode)
                huffman_table.numValues += i;
            huffman_table.values.resize(huffman_table.numValues);
            file.Read(huffman_table.values.data(), huffman_table.numValues, start + readed + 17);
            readed += 17 + huffman_table.numValues;
        }
        start += length;

        return start;
    }

    uint64_t Segment_DQT::Read(BaseFile& file, uint64_t start)
    {
        length = ReadSegmentLength(file, start);

        uint64_t readed = 2;
        while (readed < length)
        {
            QuantizationTable_JPEG& quantization_table = quantizationTables.emplace_back();
            file.Read(&quantization_table, 1, start + readed);
            uint8_t precision = quantization_table.TablePrecision() + 1;
            if (precision != 1 && precision != 2)
                return start + length;
            uint8_t table_size = 64 * precision;

            // 64 valeurs de 1 ou 2 octets
            std::array<uint8_t, 128> bytes{};
            file.Read(bytes.data(), table_size, start + readed + 1);
            BitReader reader;
            reader.Reset(bytes);
            for (uint16_t& value : quantization_table.values)
            {
                if (precision == 2)
                    reader.Read(value, EBitOrder::LSB_FIRST, EEndianness::BIG);
                else
                    value = reader.ReadBitsLSB(8);
            }
            readed += 1 + table_size;
        }
        start += length;

        return start;
    }

    uint64_t Segment_DRI::Read(BaseFile& file, uint64_t start)
    {
        uint8_t bytes[4]{};
        file.Read(bytes, sizeof(bytes), start);

        BitReader reader;
        reader.Reset(bytes);
        reader.Read(length, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(restartInterval, EBitOrder::LSB_FIRST, EEndianness::BIG);
        start += length;

        return start;
    }

    uint64_t Segment_SOS::Read(BaseFile& file, uint64_t start)
    {
        uint8_t bytes[3]{};
        file.Read(bytes, sizeof(bytes), start);
        start += sizeof(bytes);

        BitReader reader;
        reader.Reset(bytes);
        reader.Read(length, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(numComponent);

        components.resize(numComponent);
        file.Read(components.data(), sizeof(Component_SOS) * numComponent, start);
        start += sizeof(Component_SOS) * numComponent;

        file.Read(&spectralSelectionStart, 3, start);
        start += 3;

        segments.emplace_back();

        return start;
    }
} // namespace fm
