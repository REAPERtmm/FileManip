#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace fm
{

    struct Token_DEFLATE
    {
        uint16_t length   = 0; // 0 : c'est un octet seul
        uint16_t distance = 0;
        uint8_t literal   = 0;
    };

    std::vector<Token_DEFLATE> FindTokens(std::span<const uint8_t> input);


} // namespace fm
