#include <image/jpeg/meta_jpeg.h>

#include <helper/bit_helper.h>

namespace fm
{
    uint64_t Segment_APP::Read(BaseFile& file, uint64_t start)
    {
        file.Read(&length, 2, start);
        length = BitHelper::InverseEndianness(&length);
        start += 2;

        if (length > 2)
        {
            data.resize(length - 2);
            file.Read(data.data(), length - 2, start);
            start += length - 2;
        }

        return start;
    }
} // namespace fm
