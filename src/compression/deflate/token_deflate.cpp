#include <compression/deflate/token_deflate.h>

namespace fm
{
    std::vector<Token_DEFLATE> FindTokens(std::span<const uint8_t> input)
    {
        std::vector<Token_DEFLATE> tokens{};

        for (auto byte : input)
        {
            tokens.push_back({ .length   = 0,
                               .distance = 0,
                               .literal  = byte });
        }
        return tokens;
    }
} // namespace fm
