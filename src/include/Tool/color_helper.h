#pragma once

#include <cstdint>

namespace fm {

    struct RGBA8u {
        uint8_t R{0};
        uint8_t G{0};
        uint8_t B{0};
        uint8_t A{0};
    };

    struct RGB8u {
        uint8_t R{0};
        uint8_t G{0};
        uint8_t B{0};
    };

    struct BGRA8u {
        uint8_t B{0};
        uint8_t G{0};
        uint8_t R{0};
        uint8_t A{0};
    };

    struct BGR8u {
        uint8_t B{0};
        uint8_t G{0};
        uint8_t R{0};
    };

    struct RGBA16u {
        uint16_t R{0};
        uint16_t G{0};
        uint16_t B{0};
        uint16_t A{0};
    };

    struct RGB16u {
        uint16_t R{0};
        uint16_t G{0};
        uint16_t B{0};
    };

    struct RGBA32f {
        float R{0.0f};
        float G{0.0f};
        float B{0.0f};
        float A{0.0f};
    };


} // fm