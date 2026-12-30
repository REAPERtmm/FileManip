#include <image/jpeg/header_jpeg.h>

#include <helper/bit_helper.h>

namespace fm
{
    uint16_t ReadSegmentLength(BaseFile& file, uint64_t start)
    {
        uint8_t bytes[2]{};
        file.Read(bytes, sizeof(bytes), start);

        uint16_t length = 0;
        BitReader reader;
        reader.Reset(bytes);
        reader.Read(length, EBitOrder::LSB_FIRST, EEndianness::BIG);
        return length;
    }

    bool Segment_SOF::IsMarker(uint8_t marker)
    {
        return (marker & 0xf0) == 0xC0 && marker != 0xC4 && marker != 0xC8 && marker != 0xCC;
    }

    uint64_t Segment_SOF::Read(BaseFile& file, uint64_t start, uint8_t marker)
    {
        modeDCT = static_cast<EModeDCT_JPEG>(marker);
        uint8_t bytes[8]{};
        file.Read(bytes, sizeof(bytes), start);
        start += sizeof(bytes);

        BitReader reader;
        reader.Reset(bytes);
        reader.Read(length, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(precision);
        reader.Read(height, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(width, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(numComponent);

        components.clear();
        if (numComponent > 0)
        {
            components.resize(numComponent);
            file.Read(components.data(), sizeof(Component_SOF) * numComponent, start);
            start += sizeof(Component_SOF) * numComponent;
        }
        return start;
    }
} // namespace fm
