#pragma once

#include <cstdint>

namespace fm
{

    struct ColorRGBA8u
    {
        uint8_t r{ 0 };
        uint8_t g{ 0 };
        uint8_t b{ 0 };
        uint8_t a{ 0 };
    };

    struct ColorRGB8u
    {
        uint8_t r{ 0 };
        uint8_t g{ 0 };
        uint8_t b{ 0 };
    };

    struct ColorBGRA8u
    {
        uint8_t b{ 0 };
        uint8_t g{ 0 };
        uint8_t r{ 0 };
        uint8_t a{ 0 };
    };

    struct ColorBGR8u
    {
        uint8_t b{ 0 };
        uint8_t g{ 0 };
        uint8_t r{ 0 };
    };

    struct ColorRGBA16u
    {
        uint16_t r{ 0 };
        uint16_t g{ 0 };
        uint16_t b{ 0 };
        uint16_t a{ 0 };
    };

    struct ColorRGB16u
    {
        uint16_t r{ 0 };
        uint16_t g{ 0 };
        uint16_t b{ 0 };
    };

    struct ColorRGBA32f
    {
        float r{ 0.0f };
        float g{ 0.0f };
        float b{ 0.0f };
        float a{ 0.0f };
    };


} // namespace fm
