#include <image/jpeg/segment_jpeg.h>

#include <helper/bit_helper.h>

namespace fm
{
    uint64_t Segment_DHT::Read(BaseFile& file, uint64_t start)
    {
        file.Read(&length, 2, start);
        length = BitHelper::InverseEndianness(&length);

        uint64_t readed = 2;
        while (readed < length)
        {
            huffmanTables.push_back({});
            HuffmanTable_JPEG& huffman_table = huffmanTables.back();
            file.Read(&huffman_table, 17, start + 2 + readed);
            huffman_table.numValues = 0;
            for (const uint8_t i : huffman_table.numHuffmanCode)
                huffman_table.numValues += i;
            huffman_table.values.resize(huffman_table.numValues);
            readed += 17 + huffman_table.numValues;
        }
        start += length;

        return start;
    }

    uint64_t Segment_DQT::Read(BaseFile& file, uint64_t start)
    {
        file.Read(&length, 2, start);
        length = BitHelper::InverseEndianness(&length);

        uint64_t readed = 2;
        while (readed < length)
        {
            quantizationTables.push_back({});
            QuantizationTable_JPEG& quantization_table = quantizationTables.back();
            file.Read(&quantization_table, 1, start + 2 + readed);
            uint8_t precision  = quantization_table.TablePrecision();
            uint8_t table_size = 64 * (precision + 1);
            for (uint8_t i = 0; i < 64; ++i)
            {
                uint16_t value = 0;
                file.Read(&value, precision, start + 2 + readed + 1 + i);
                if (precision == 1)
                    value = BitHelper::InverseEndianness(&value);
                quantization_table.values[i] = value;
            }
            readed += 1 + table_size;
        }
        start += length;

        return start;
    }

    uint64_t Segment_DRI::Read(BaseFile& file, uint64_t start)
    {
        file.Read(this, sizeof(Segment_DRI), start);
        length          = BitHelper::InverseEndianness(&length);
        restartInterval = BitHelper::InverseEndianness(&restartInterval);
        start += length;

        return start;
    }

    uint64_t Segment_SOS::Read(BaseFile& file, uint64_t start)
    {
        file.Read(&length, 3, start);
        length = BitHelper::InverseEndianness(&length);
        start += 3;

        components.resize(numComponent);
        file.Read(components.data(), sizeof(Component_SOS) * numComponent, start);
        start += sizeof(Component_SOS) * numComponent;

        file.Read(&spectralSelectionStart, 3, start);
        start += 3;

        segments.emplace_back();

        return start;
    }
} // namespace fm
