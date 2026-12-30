#include <compression/deflate/table_deflate.h>

#include <algorithm>

namespace fm
{
    const HuffmanTable& Table_DEFLATE::GetFixedLiteralTable()
    {
        static const HuffmanTable FIXED_LITERAL_TABLE = []
        {
            std::array<uint8_t, 288> lengths{};
            std::fill(lengths.begin(), lengths.begin() + 144, uint8_t{ 8 });
            std::fill(lengths.begin() + 144, lengths.begin() + 256, uint8_t{ 9 });
            std::fill(lengths.begin() + 256, lengths.begin() + 280, uint8_t{ 7 });
            std::fill(lengths.begin() + 280, lengths.end(), uint8_t{ 8 });

            HuffmanTable table;
            table.BuildFromLengths(lengths);
            return table;
        }();
        return FIXED_LITERAL_TABLE;
    }

    const HuffmanTable& Table_DEFLATE::GetFixedDistanceTable()
    {
        static const HuffmanTable FIXED_DISTANCE_TABLE = []
        {
            std::array<uint8_t, 32> lengths{};
            lengths.fill(5);

            HuffmanTable table;
            table.BuildFromLengths(lengths);
            return table;
        }();
        return FIXED_DISTANCE_TABLE;
    }
} // namespace fm
