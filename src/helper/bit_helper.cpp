#include <helper/bit_helper.h>

#include <algorithm>


namespace fm
{
    uint8_t BitHelper::CountTrailingZeros(uint32_t mask)
    {
        if (mask == 0)
            return 0;
        uint8_t shift = 0;
        while ((mask & 1) == 0)
        {
            mask >>= 1;
            shift++;
        }
        return shift;
    }

    uint8_t BitHelper::CountSetBits(uint32_t mask)
    {
        uint8_t count = 0;
        while (mask)
        {
            count += mask & 1;
            mask >>= 1;
        }
        return count;
    }

    uint8_t BitHelper::CreateLeftMask(uint8_t bit_count)
    {
        uint32_t mask = 0;
        for (uint8_t i = 0; i < 8; ++i)
        {
            mask <<= 1;
            if (i < bit_count)
            {
                mask += 1;
            }
        }
        return mask;
    }

    uint8_t BitHelper::ScaleTo255(uint32_t value, int bit_width)
    {
        uint32_t max_value = (1 << bit_width) - 1;
        return static_cast<uint8_t>((value * 255) / max_value);
    }

    uint16_t BitHelper::InverseEndianness(const uint16_t* value)
    {
        const uint8_t* ptr = static_cast<const uint8_t*>(static_cast<const void*>(value));
        return static_cast<uint16_t>(ptr[0]) << 8 | static_cast<uint16_t>(ptr[1]);
    }

    uint32_t BitHelper::InverseEndianness(const uint32_t* value)
    {
        const uint8_t* ptr = static_cast<const uint8_t*>(static_cast<const void*>(value));
        return static_cast<uint32_t>(ptr[0]) << 24 | static_cast<uint32_t>(ptr[1]) << 16 | static_cast<uint32_t>(ptr[2]) << 8 | static_cast<uint32_t>(ptr[3]);
    }

    uint64_t BitHelper::InverseEndianness(const uint64_t* value)
    {
        const uint8_t* ptr = PointerCast<const uint8_t>(value);
        return static_cast<uint64_t>(ptr[0]) << 56 | static_cast<uint64_t>(ptr[1]) << 48 | static_cast<uint64_t>(ptr[2]) << 40 | static_cast<uint64_t>(ptr[3]) << 32 | static_cast<uint64_t>(ptr[4]) << 24 | static_cast<uint64_t>(ptr[5]) << 16 | static_cast<uint64_t>(ptr[6]) << 8 | static_cast<uint64_t>(ptr[7]);
    }


    void BitHelper::InverseEndianness(uint8_t* data, uint8_t size)
    {
        for (uint8_t i = 0; i * 2 < size - 1; ++i)
        {
            uint8_t& a = data[i];
            uint8_t& b = data[size - i - 1];
            a          = a ^ b;
            b          = a ^ b;
            a          = a ^ b;
        }
    }

    char BitHelper::ReadAsChar(uint8_t v)
    {
        return *PointerCast<char>(&v);
    }

    std::string BitHelper::ReadNextAsString(BaseFile& file, uint64_t start)
    {
        uint64_t string_size = 0;
        while (true)
        {
            if (file.EndOfFile(start + string_size))
                break;

            uint8_t byte;
            file.Read(&byte, 1, start + string_size);
            string_size++;
            if (byte == 0)
                break;
        }

        std::string r;
        r.resize(string_size);
        file.Read(r.data(), string_size, start);
        return r;
    }

    std::string BitHelper::ReadNextAsString(const uint8_t* data, uint64_t data_size, uint64_t start)
    {
        uint64_t string_size = 0;
        while (true)
        {
            if (start + string_size >= data_size)
                break;

            uint8_t byte = data[start + string_size];
            string_size++;
            if (byte == 0)
                break;
        }

        std::string r;
        r.resize(string_size);
        memcpy(r.data(), data + start, string_size);
        return r;
    }

    void BitReader::Reset(std::span<const uint8_t> data, uint8_t bit_shift)
    {
        m_flux       = data;
        m_bytePos    = 0;
        m_bitPos     = bit_shift;
        m_overflowed = false;
    }
    void BitReader::Reset(const uint8_t* data, uint64_t data_size, uint8_t bit_shift)
    {
        m_flux       = std::span(data, data_size);
        m_bytePos    = 0;
        m_bitPos     = bit_shift;
        m_overflowed = false;
    }

    bool BitReader::HasOverflowed() const
    {
        return m_overflowed;
    }

    std::span<const uint8_t> BitReader::ReadBytes(uint64_t count)
    {
        if (m_bytePos > m_flux.size() || count > m_flux.size() - m_bytePos)
        {
            m_overflowed = true;
            return {};
        }
        const std::span<const uint8_t> bytes = m_flux.subspan(m_bytePos, count);
        m_bytePos += count;
        return bytes;
    }

    void BitReader::AlignToByte()
    {
        if (m_bitPos == 0)
            return;
        m_bytePos += 1;
        m_bitPos = 0;
    }

    void BitReader::AdvanceBits(uint32_t offset)
    {
        m_bitPos += offset;
        while (m_bitPos >= 8)
        {
            m_bitPos -= 8;
            AdvanceBytes(1);
        }
    }

    void BitReader::AdvanceBytes(uint32_t offset)
    {
        m_bytePos += offset;
    }

    void BitReader::RewindBits(uint32_t offset)
    {
        m_bitPos -= offset;
        while (m_bitPos < 0)
        {
            m_bitPos += 8;
            RewindBytes(1);
        }
    }

    void BitReader::RewindBytes(uint32_t offset)
    {
        if (offset > m_bytePos)
        {
            m_bytePos = 0;
            m_bitPos  = 0;
            return;
        }
        m_bytePos -= offset;
    }

    uint64_t BitReader::ReadBitsLSB(uint8_t n)
    {
        if (n > 64)
        {
            std::cerr << "Unable to read that many bits at once" << std::endl;
            return 0;
        }
        uint64_t result = 0;
        for (int i = 0; i < n; i++)
        {
            uint64_t bit = ReadBit();
            result |= (bit << i);
        }
        return result;
    }

    uint64_t BitReader::ReadBitsMSB(uint8_t n)
    {
        if (n > 64)
        {
            std::cerr << "Unable to read that many bits at once" << std::endl;
            return 0;
        }
        uint64_t result = 0;
        for (int i = 0; i < n; i++)
        {
            uint64_t bit = ReadBit();
            result |= (bit << (n - i - 1));
        }
        return result;
    }

    std::string BitReader::ReadAsString(EBitOrder bit_order)
    {
        auto it = READ_ORDER_FUNCTIONS.find(bit_order);
        if (it == READ_ORDER_FUNCTIONS.end())
            return "";

        std::stringstream stream{};
        char c = 'A';
        while (c != '\0')
        {
            c = BitHelper::ReadAsChar((this->*(it->second))(8));
            stream << c;
        }
        return stream.str();
    }
    void BitReader::ReadSpan(void* output, uint64_t output_size, uint64_t element_size, EBitOrder bit_order, EEndianness endianness)
    {
        uint8_t* ptr = BitHelper::PointerCast<uint8_t>(output);

        auto it = READ_ORDER_FUNCTIONS.find(bit_order);
        if (it == READ_ORDER_FUNCTIONS.end())
            return;
        auto read_function = it->second;

        for (uint64_t i_element = 0; i_element < output_size; ++i_element)
        {
            uint64_t i = i_element * element_size;
            for (uint64_t i_byte = 0; i_byte < element_size; i_byte++)
            {
                uint64_t index = 0;
                if (endianness == EEndianness::BIG)
                    index = element_size - i_byte - 1;
                else
                    index = i_byte;

                ptr[i + index] = (this->*read_function)(8);
            }
        }
    }

    uint8_t BitReader::ReadBit()
    {
        if (m_bytePos >= m_flux.size())
        {
            m_overflowed = true;
            return 0;
        }
        uint8_t bit = (m_flux[m_bytePos] >> m_bitPos) & 1;
        AdvanceBits(1);
        return bit;
    }

    const uint8_t* BitReader::Data() const
    {
        return m_flux.data() + std::min<uint64_t>(m_bytePos, m_flux.size());
    }

    uint8_t BitReader::GetCurrentBitCount() const
    {
        return m_bytePos * 8 + m_bitPos;
    }

    uint64_t BitReader::GetCurrentByteCount() const
    {
        return m_bytePos;
    }

    BitWriter::BitWriter() : m_bitPos(0), m_bytePos(0)
    {
        m_flux.reserve(32);
        m_flux.push_back(0);
    }

    void BitWriter::Reset()
    {
        m_bitPos  = 0;
        m_bytePos = 0;
        m_flux    = { 0 };
    }

    const uint8_t* BitWriter::Data() const
    {
        return m_flux.data();
    }

    uint64_t BitWriter::BytesWritten() const
    {
        return m_bytePos + (m_bitPos == 0 ? 0 : 1);
    }

    uint64_t BitWriter::BitsWritten() const
    {
        return m_bytePos * 8 + m_bitPos;
    }

    void BitWriter::AdvanceBits(uint32_t offset)
    {
        m_bitPos += offset;
        while (m_bitPos >= 8)
        {
            m_bitPos -= 8;
            AdvanceBytes(1);
        }
    }

    void BitWriter::AdvanceBytes(uint32_t offset)
    {
        for (uint32_t i = 0; i < offset; ++i)
        {
            m_bytePos++;
            if (m_flux.size() <= m_bytePos)
            {
                m_flux.push_back(0);
            }
        }
    }

    void BitWriter::RewindBits(uint32_t offset)
    {
        m_bitPos -= offset;
        while (m_bitPos < 0)
        {
            m_bitPos += 8;
            RewindBytes(1);
        }
    }

    void BitWriter::RewindBytes(uint32_t offset)
    {
        if (offset > m_bytePos)
        {
            m_bytePos = 0;
            m_bitPos  = 0;
            return;
        }
        m_bytePos -= offset;
    }

    void BitWriter::AlignToByte()
    {
        while (m_bitPos != 0)
        {
            WriteBit(0);
        }
    }


    void BitWriter::WriteBit(uint8_t bit)
    {
        if (bit)
            m_flux[m_bytePos] |= 1 << m_bitPos;
        AdvanceBits(1);
    }

    void BitWriter::WriteBitsMSB(uint64_t bits, uint8_t bit_count)
    {
        if (bit_count > 64)
        {
            std::cerr << "Unable to read that many bits at once" << std::endl;
            return;
        }
        for (uint64_t i = 0; i < bit_count; ++i)
        {
            uint8_t bit = bits >> (bit_count - i - 1) & 1;
            WriteBit(bit);
        }
    }

    void BitWriter::WriteBitsLSB(uint64_t bits, uint8_t bit_count)
    {
        if (bit_count > 64)
        {
            std::cerr << "Unable to read that many bits at once" << std::endl;
            return;
        }
        for (uint64_t i = 0; i < bit_count; ++i)
        {
            uint8_t bit = bits >> i & 1;
            WriteBit(bit);
        }
    }
    void BitWriter::WriteSpan(const void* span, uint64_t span_size, uint64_t element_size, EBitOrder bit_order, EEndianness endianness)
    {
        const uint8_t* ptr = BitHelper::PointerCast<uint8_t>(span);

        auto it = WRITE_ORDER_FUNCTIONS.find(bit_order);
        if (it == WRITE_ORDER_FUNCTIONS.end())
            return;
        auto write_function = it->second;

        for (uint64_t i_element = 0; i_element < span_size; i_element++)
        {
            uint64_t i = i_element * element_size;
            for (uint64_t i_byte = 0; i_byte < element_size; i_byte++)
            {
                uint64_t index = 0;
                if (endianness == EEndianness::BIG)
                    index = element_size - i_byte - 1;
                else
                    index = i_byte;

                (this->*write_function)(ptr[i + index], 8);
            }
        }
    }
} // namespace fm
