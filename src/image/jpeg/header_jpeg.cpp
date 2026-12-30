#include <image/jpeg/header_jpeg.h>

#include <helper/bit_helper.h>

namespace fm
{
    bool Segment_SOF::IsMarker(uint8_t marker)
    {
        return (marker & 0xf0) == 0xC0 && marker != 0xC4 && marker != 0xC8 && marker != 0xCC;
    }

    uint64_t Segment_SOF::Read(BaseFile& file, uint64_t start, uint8_t marker)
    {
        modeDCT = static_cast<EModeDCT_JPEG>(marker);
        file.Read(static_cast<SegmentInfo_SOF*>(this), sizeof(SegmentInfo_SOF), start);
        start += sizeof(SegmentInfo_SOF);

        length = BitHelper::InverseEndianness(&length);
        width  = BitHelper::InverseEndianness(&width);
        height = BitHelper::InverseEndianness(&height);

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
