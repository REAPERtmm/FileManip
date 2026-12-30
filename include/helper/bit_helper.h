#pragma once

#include <cstdint>
#include <cstring>
#include <iostream>
#include <map>
#include <span>
#include <sstream>
#include <string>
#include <vector>

#include <file/stream/base_file.h>

namespace fm
{
    struct BitHelper
    {
        template <typename T>
        static T* PointerCast(void* ptr)
        {
            return static_cast<T*>(ptr);
        }

        template <typename T>
        static const T* PointerCast(const void* ptr)
        {
            return static_cast<const T*>(ptr);
        }

        // count_trailing_zeros(0b11100000) = 5
        static uint8_t CountTrailingZeros(uint32_t mask);

        // count_set_bits(0b11100000) = 3
        static uint8_t CountSetBits(uint32_t mask);

        // create_left_mask1(3) = 0b11100000
        static uint8_t CreateLeftMask(uint8_t bit_count);

        // scale_to_255(128, 16) = 0.25 * 255 = 64
        static uint8_t ScaleTo255(uint32_t value, int bit_width);

        static uint16_t InverseEndianness(const uint16_t* value);

        static uint32_t InverseEndianness(const uint32_t* value);

        static uint64_t InverseEndianness(const uint64_t* value);

        static void InverseEndianness(uint8_t* data, uint8_t size);

        static char ReadAsChar(uint8_t v);

        [[deprecated]] static std::string ReadNextAsString(BaseFile& file, uint64_t start);

        [[deprecated]] static std::string ReadNextAsString(const uint8_t* data, uint64_t data_size, uint64_t start);
    };

    enum class EBitOrder
    {
        LSB_FIRST,
        MSB_FIRST
    };

    enum class EEndianness
    {
        LITTLE,
        BIG
    };

    // Lire après la fin des données est sans danger : les bits manquants valent 0 et HasOverflowed() devient true.
    class BitReader
    {
        std::span<const uint8_t> m_flux;
        uint64_t m_bytePos = 0;
        int64_t m_bitPos   = 0;
        bool m_overflowed  = false;

    public:
        BitReader() = default;

        BitReader(const BitReader& reader)            = delete;
        BitReader& operator=(const BitReader& reader) = delete;

        // Les données ne sont pas copiées : elles doivent rester valides pendant la lecture
        void Reset(std::span<const uint8_t> data, uint8_t bit_shift = 0);

        void Reset(const uint8_t* data, uint64_t data_size, uint8_t bit_shift = 0);

        // true si une lecture a dépassé la fin des données depuis le dernier Reset()
        [[nodiscard]] bool HasOverflowed() const;

        [[nodiscard]] const uint8_t* Data() const;

        [[nodiscard]] uint8_t GetCurrentBitCount() const;

        [[nodiscard]] uint64_t GetCurrentByteCount() const;

        void AlignToByte();

        void AdvanceBits(uint32_t offset);

        void AdvanceBytes(uint32_t offset);

        void RewindBits(uint32_t offset);

        void RewindBytes(uint32_t offset);

        uint8_t ReadBit();

        uint64_t ReadBitsLSB(uint8_t n);

        uint64_t ReadBitsMSB(uint8_t n);

        // Donne accès à count octets sans les copier, à partir de l'octet courant (voir AlignToByte).
        // Vide si les données n'en contiennent pas assez.
        std::span<const uint8_t> ReadBytes(uint64_t count);

        std::string ReadAsString(EBitOrder bit_order = EBitOrder::LSB_FIRST);

        template <typename T>
        void Read(T& output, EBitOrder bit_order = EBitOrder::LSB_FIRST, EEndianness endianness = EEndianness::LITTLE)
        {
            ReadSpan(&output, 1, sizeof(T), bit_order, endianness);
        }

        void ReadSpan(void* output, uint64_t output_size, uint64_t element_size = 1, EBitOrder bit_order = EBitOrder::LSB_FIRST, EEndianness endianness = EEndianness::LITTLE);

        template <typename T>
        static void PrintAsBinary(const T& value, const char* before = "", char end_line = '\n')
        {
            constexpr uint64_t ITERATION_COUNT = sizeof(T) * 8;
            BitReader r;
            r.Reset(BitHelper::PointerCast<uint8_t>(&value), sizeof(T));
            std::cout << before;
            for (uint64_t i = 0; i < ITERATION_COUNT; ++i)
            {
                if (i != 0 && i % 8 == 0)
                    std::cout << " ";
                std::cout << static_cast<uint16_t>(r.ReadBit());
            }
            std::cout << end_line;
        }

    private:
        using BitReaderFunction                                           = uint64_t (BitReader::*)(uint8_t bit_count);
        const std::map<EBitOrder, BitReaderFunction> READ_ORDER_FUNCTIONS = {
            { EBitOrder::LSB_FIRST, &BitReader::ReadBitsLSB },
            { EBitOrder::MSB_FIRST, &BitReader::ReadBitsMSB },
        };
    };

    class BitWriter
    {
        std::vector<uint8_t> m_flux;
        int64_t m_bitPos;
        uint64_t m_bytePos;

    public:
        BitWriter();

        BitWriter(const BitWriter& reader) = delete;

        BitWriter& operator=(const BitWriter& reader) = delete;

        void Reset();

        [[nodiscard]] const uint8_t* Data() const;

        [[nodiscard]] uint64_t BytesWritten() const;

        [[nodiscard]] uint64_t BitsWritten() const;

        void AdvanceBits(uint32_t offset);

        void AdvanceBytes(uint32_t offset);

        void RewindBits(uint32_t offset);

        void RewindBytes(uint32_t offset);

        void AlignToByte();

        void WriteBit(uint8_t bit);

        void WriteBitsMSB(uint64_t bits, uint8_t bit_count);

        void WriteBitsLSB(uint64_t bits, uint8_t bit_count);

        template <typename T>
        void Write(const T& input, EBitOrder bit_order = EBitOrder::LSB_FIRST,
                   EEndianness endianness = EEndianness::LITTLE)
        {
            WriteSpan(&input, 1, sizeof(T), bit_order, endianness);
        }

        void WriteSpan(const void* span, uint64_t span_size, uint64_t element_size = 1, EBitOrder bit_order = EBitOrder::LSB_FIRST, EEndianness endianness = EEndianness::LITTLE);

    private:
        using BitWriterFunction                                            = void (BitWriter::*)(uint64_t bits, uint8_t bit_count);
        const std::map<EBitOrder, BitWriterFunction> WRITE_ORDER_FUNCTIONS = {
            { EBitOrder::LSB_FIRST, &BitWriter::WriteBitsLSB },
            { EBitOrder::MSB_FIRST, &BitWriter::WriteBitsMSB },
        };
    };
} // namespace fm
