#include <compression/deflate/token_deflate.h>

#include <algorithm>

namespace fm
{

    namespace
    {
        uint16_t GetMatchLength(std::span<const uint8_t> input, uint64_t candidate, uint64_t position)
        {
            uint16_t length = 0;
            while (length < 258)
            {
                if (position + length >= input.size())
                    break;

                if (input[candidate + length] != input[position + length])
                    break;
                length++;
            }
            return length;
        }
    } // namespace

    std::vector<Token_DEFLATE> FindTokens(std::span<const uint8_t> input)
    {
        std::vector<Token_DEFLATE> tokens{};

        uint64_t position = 0;
        while (position < input.size())
        {
            uint16_t best_length   = 0;
            uint16_t best_distance = 0;

            uint64_t max = std::min(position, uint64_t{ 32768 });
            for (uint64_t distance = 1; distance <= max; ++distance)
            {
                uint64_t length = GetMatchLength(input, position - distance, position);
                if (length > best_length)
                {
                    best_length   = length;
                    best_distance = distance;
                }
            }

            if (best_length >= 3)
            {
                tokens.push_back({ .length   = best_length,
                                   .distance = best_distance,
                                   .literal  = 0 });
                position += best_length;
            }
            else
            {
                tokens.push_back({ .length   = 0,
                                   .distance = 0,
                                   .literal  = input[position] });
                ++position;
            }
        }

        return tokens;
    }

} // namespace fm
