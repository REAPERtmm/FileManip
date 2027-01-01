

#include <compression/huffman/huffman_length.h>

#include <algorithm>
#include <queue>
#include <functional>

namespace fm
{
    namespace
    {
        struct HuffmanGroup
        {
            uint64_t frequency = 0;
            std::vector<uint16_t> symbols;

            bool operator>(const HuffmanGroup& other) const { return frequency > other.frequency; }
        };

        std::vector<uint8_t> MakeUnlimitedLengths(std::span<const uint64_t> frequencies)
        {
            std::priority_queue<HuffmanGroup, std::vector<HuffmanGroup>, std::greater<HuffmanGroup>> groups;
            std::vector<uint8_t> lengths{};
            lengths.resize(frequencies.size());

            for (uint16_t i = 0; i < frequencies.size(); ++i)
            {
                if (frequencies[i] != 0)
                {
                    groups.push(HuffmanGroup{ .frequency = frequencies[i], .symbols = { i } });
                }
            }
            if (groups.size() == 1)
            {
                auto& group = groups.top();
                lengths[group.symbols[0]]++;
            }

            while (groups.size() > 1)
            {
                auto first = groups.top();
                groups.pop();

                auto second = groups.top();
                groups.pop();

                auto merged = HuffmanGroup{ .frequency = first.frequency + second.frequency, .symbols = {} };
                merged.symbols.reserve(first.symbols.size() + second.symbols.size());
                merged.symbols.insert(merged.symbols.end(), first.symbols.begin(), first.symbols.end());
                merged.symbols.insert(merged.symbols.end(), second.symbols.begin(), second.symbols.end());
                for (auto& symbol : merged.symbols)
                {
                    lengths[symbol]++;
                }
                groups.push(merged);
            }

            return lengths;
        }
    } // namespace

    std::vector<uint8_t> MakeHuffmanLengthsFromFrequencies(std::span<const uint64_t> frequencies, uint64_t max_bit_count)
    {
        std::vector<uint64_t> input{ frequencies.begin(), frequencies.end() };
        while (true)
        {
            std::vector<uint8_t> lengths = MakeUnlimitedLengths(input);
            bool valid                   = true;
            for (auto& length : lengths)
            {
                if (length > max_bit_count)
                {
                    valid = false;
                    break;
                }
            }

            if (valid)
                return lengths;

            for (auto& frequency : input)
            {
                if (frequency != 0)
                    frequency = std::max(uint64_t{ 1 }, frequency / 2);
            }
        }
    }

} // namespace fm
