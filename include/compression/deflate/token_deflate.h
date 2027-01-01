#pragma once

#include <cstdint>
#include <list>
#include <span>
#include <vector>
#include <unordered_map>

namespace fm
{

    struct Token_DEFLATE
    {
        uint16_t length   = 0; // 0 : c'est un octet seul
        uint16_t distance = 0;
        uint8_t literal   = 0;
    };

    struct CandidateFinder_DEFLATE
    {
        std::unordered_map<uint32_t, std::list<uint64_t>> candidates;

        const std::list<uint64_t>* GetCandidates(std::span<const uint8_t> input, uint64_t position) const;

        void RegisterCandidates(std::span<const uint8_t> input, uint64_t start, uint64_t count);

        static uint32_t MakeCandidate(std::span<const uint8_t> input, uint64_t position);
    };

    std::vector<Token_DEFLATE> FindTokens(std::span<const uint8_t> input);

    constexpr uint64_t MAX_CANDIDATE_RANGE = 32768;
    constexpr uint64_t MAX_CANDIDATE_COUNT = 128;

} // namespace fm
