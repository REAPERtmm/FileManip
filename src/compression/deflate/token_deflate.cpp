#include <compression/deflate/token_deflate.h>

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


    const std::list<uint64_t>* CandidateFinder_DEFLATE::GetCandidates(std::span<const uint8_t> input, uint64_t position) const
    {
        uint32_t candidate     = MakeCandidate(input, position);
        auto candidate_indices = candidates.find(candidate);
        if (candidate_indices == candidates.end())
            return nullptr;
        return &candidate_indices->second;
    }

    void CandidateFinder_DEFLATE::RegisterCandidates(std::span<const uint8_t> input, uint64_t start, uint64_t count)
    {
        for (uint64_t i = 0; i < count; ++i)
        {
            uint64_t current       = start + i;
            uint32_t candidate     = MakeCandidate(input, current);
            auto candidate_indices = candidates.find(candidate);
            if (candidate_indices != candidates.end())
            {
                candidate_indices->second.emplace_front(current);
                if (candidate_indices->second.size() > MAX_CANDIDATE_COUNT)
                {
                    candidate_indices->second.pop_back();
                }
            }
            else
            {
                candidates.insert({ candidate, { current } });
            }
        }
    }

    uint32_t CandidateFinder_DEFLATE::MakeCandidate(std::span<const uint8_t> input, uint64_t position)
    {
        uint8_t p0 = position + 0 < input.size() ? input[position + 0] : 0;
        uint8_t p1 = position + 1 < input.size() ? input[position + 1] : 0;
        uint8_t p2 = position + 2 < input.size() ? input[position + 2] : 0;
        return p0 << 16 | p1 << 8 | p2;
    }

    std::vector<Token_DEFLATE> FindTokens(std::span<const uint8_t> input)
    {
        std::vector<Token_DEFLATE> tokens{};
        CandidateFinder_DEFLATE candidates{};

        uint64_t position = 0;
        while (position < input.size())
        {
            uint16_t best_length   = 0;
            uint16_t best_distance = 0;

            if (position + 3 <= input.size())
            {
                auto* candidate_indices = candidates.GetCandidates(input, position);
                if (candidate_indices != nullptr)
                {
                    for (auto candidate : *candidate_indices)
                    {
                        uint64_t distance = position - candidate;
                        if (distance > MAX_CANDIDATE_RANGE)
                            break;

                        uint64_t length = GetMatchLength(input, candidate, position);
                        if (length > best_length)
                        {
                            best_length   = length;
                            best_distance = distance;
                        }
                    }
                }
            }

            uint64_t advance;
            if (best_length >= 3)
            {
                tokens.push_back({ .length = best_length, .distance = best_distance });
                advance = best_length;
            }
            else
            {
                tokens.push_back({ .literal = input[position] });
                advance = 1;
            }

            candidates.RegisterCandidates(input, position, advance);
            position += advance;
        }

        return tokens;
    }

} // namespace fm
