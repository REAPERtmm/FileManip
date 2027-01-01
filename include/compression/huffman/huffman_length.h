

#pragma once
#include <cstdint>
#include <span>
#include <vector>

namespace fm
{

    std::vector<uint8_t> MakeHuffmanLengthsFromFrequencies(std::span<const uint64_t> frequencies, uint64_t max_bit_count);

}
