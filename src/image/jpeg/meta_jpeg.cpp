#include <image/jpeg/meta_jpeg.h>

#include <image/jpeg/header_jpeg.h>

namespace fm
{
    uint64_t Segment_APP::Read(BaseFile& file, uint64_t start)
    {
        length = ReadSegmentLength(file, start);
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
