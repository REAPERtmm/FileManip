#include <image/png/meta_png.h>

#include <iostream>
#include <utility>

#include <helper/bit_helper.h>
#include <helper/text_helper.h>

namespace fm
{
    namespace
    {
        // output n'est modifié que si la lecture réussit
        template <typename Chunk, typename... Args>
        bool ReadInto(std::optional<Chunk>& output, const Args&... args)
        {
            Chunk chunk;
            if (chunk.Read(args...) == false)
                return false;
            output = std::move(chunk);
            return true;
        }
    } // namespace

    bool Chunk_GAMA::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size != 4)
            return false;
        BitReader reader;
        reader.Reset({ data, data_size });
        reader.Read(gamma, EBitOrder::LSB_FIRST, EEndianness::BIG);
        return true;
    }

    bool Chunk_CHRM::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size != 32)
            return false;
        BitReader reader;
        reader.Reset({ data, data_size });
        reader.Read(whitePointX, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(whitePointY, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(redPointX, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(redPointY, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(greenPointX, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(greenPointY, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(bluePointX, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(bluePointY, EBitOrder::LSB_FIRST, EEndianness::BIG);
        return true;
    }

    bool Chunk_SRGB::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size != 1)
            return false;
        intent = static_cast<ERenderingIntent_PNG>(data[0]);
        return true;
    }

    bool Chunk_ICCP::Read(const uint8_t* data, uint32_t data_size)
    {
        // nom, '\0', méthode de compression, profil compressé
        profileName              = TextHelper::ReadNullTerminated(data, data_size);
        const uint64_t name_size = profileName.size() + 1;
        if (name_size + 1 > data_size)
            return false;
        compressionMethod = data[name_size];
        compressedProfile.assign(data + name_size + 1, data + data_size);
        return true;
    }

    bool Chunk_BKGD::Read(const uint8_t* data, uint32_t data_size, EColorType_PNG color_type)
    {
        BitReader reader;
        reader.Reset({ data, data_size });
        switch (color_type)
        {
            case EColorType_PNG::GRAYSCALE:
            case EColorType_PNG::GRAYSCALE_ALPHA:
                if (data_size != 2)
                    return false;
                reader.Read(value.emplace<uint16_t>(), EBitOrder::LSB_FIRST, EEndianness::BIG);
                return true;
            case EColorType_PNG::TRUE_COLOR:
            case EColorType_PNG::TRUE_COLOR_ALPHA:
                if (data_size != 6)
                    return false;
                reader.ReadSpan(&value.emplace<ColorRGB16u>(), 3, sizeof(uint16_t), EBitOrder::LSB_FIRST, EEndianness::BIG);
                return true;
            case EColorType_PNG::INDEXED:
                if (data_size != 1)
                    return false;
                value = data[0];
                return true;
            default:
                return false;
        }
    }

    bool Chunk_PHYS::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size != 9)
            return false;
        BitReader reader;
        reader.Reset({ data, data_size });
        reader.Read(pixelPerUnitX, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(pixelPerUnitY, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(unit);
        return true;
    }

    bool Chunk_SBIT::Read(const uint8_t* data, uint32_t data_size, EColorType_PNG color_type)
    {
        uint32_t channel_count = 0;
        switch (color_type)
        {
            case EColorType_PNG::GRAYSCALE:
                channel_count = 1;
                break;
            case EColorType_PNG::GRAYSCALE_ALPHA:
                channel_count = 2;
                break;
            case EColorType_PNG::TRUE_COLOR:
            case EColorType_PNG::INDEXED:
                channel_count = 3;
                break;
            case EColorType_PNG::TRUE_COLOR_ALPHA:
                channel_count = 4;
                break;
            default:
                return false;
        }
        if (data_size != channel_count)
            return false;
        bitsByChannel.assign(data, data + data_size);
        return true;
    }

    bool Chunk_SPLT::Read(const uint8_t* data, uint32_t data_size)
    {
        // nom, '\0', profondeur, entrées
        name                     = TextHelper::ReadNullTerminated(data, data_size);
        const uint64_t name_size = name.size() + 1;
        if (name_size + 1 > data_size)
            return false;
        sampleDepth = data[name_size];
        if (sampleDepth != 8 && sampleDepth != 16)
            return false;

        const uint64_t entry_size   = sampleDepth == 8 ? 6 : 10;
        const uint64_t entries_size = data_size - name_size - 1;
        if (entries_size % entry_size != 0)
            return false;

        BitReader reader;
        reader.Reset({ data + name_size + 1, entries_size });
        entries.resize(entries_size / entry_size);
        for (PaletteEntry_SPLT& entry : entries)
        {
            if (sampleDepth == 8)
            {
                entry.color.r = reader.ReadBitsLSB(8);
                entry.color.g = reader.ReadBitsLSB(8);
                entry.color.b = reader.ReadBitsLSB(8);
                entry.color.a = reader.ReadBitsLSB(8);
            }
            else
            {
                reader.ReadSpan(&entry.color, 4, sizeof(uint16_t), EBitOrder::LSB_FIRST, EEndianness::BIG);
            }
            reader.Read(entry.frequency, EBitOrder::LSB_FIRST, EEndianness::BIG);
        }
        return true;
    }

    bool Chunk_HIST::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size % 2 != 0)
            return false;
        BitReader reader;
        reader.Reset({ data, data_size });
        frequencies.resize(data_size / 2);
        reader.ReadSpan(frequencies.data(), frequencies.size(), sizeof(uint16_t), EBitOrder::LSB_FIRST, EEndianness::BIG);
        return true;
    }

    bool Chunk_TIME::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size != 7)
            return false;
        BitReader reader;
        reader.Reset({ data, data_size });
        reader.Read(year, EBitOrder::LSB_FIRST, EEndianness::BIG);
        reader.Read(month);
        reader.Read(day);
        reader.Read(hour);
        reader.Read(minute);
        reader.Read(second);
        return true;
    }

    void Meta_PNG::ReadChunk(const Chunk_PNG& chunk, EColorType_PNG color_type)
    {
        const uint8_t* data      = chunk.data.data();
        const uint32_t data_size = static_cast<uint32_t>(chunk.data.size());

        bool valid = true;
        switch (chunk.type)
        {
            case EChunkType_PNG::GAMA:
                valid = ReadInto(gama, data, data_size);
                break;
            case EChunkType_PNG::CHRM:
                valid = ReadInto(chrm, data, data_size);
                break;
            case EChunkType_PNG::SRGB:
                valid = ReadInto(srgb, data, data_size);
                break;
            case EChunkType_PNG::ICCP:
                valid = ReadInto(iccp, data, data_size);
                break;
            case EChunkType_PNG::BKGD:
                valid = ReadInto(bkgd, data, data_size, color_type);
                break;
            case EChunkType_PNG::PHYS:
                valid = ReadInto(phys, data, data_size);
                break;
            case EChunkType_PNG::SBIT:
                valid = ReadInto(sbit, data, data_size, color_type);
                break;
            case EChunkType_PNG::HIST:
                valid = ReadInto(hist, data, data_size);
                break;
            case EChunkType_PNG::TIME:
                valid = ReadInto(time, data, data_size);
                break;
            case EChunkType_PNG::SPLT:
            {
                Chunk_SPLT suggested_palette;
                valid = suggested_palette.Read(data, data_size);
                if (valid)
                    splt.push_back(std::move(suggested_palette));
                break;
            }
            default:
                break;
        }

        if (valid == false)
            std::cerr << "Invalid metadata chunk ignored" << std::endl;
    }
} // namespace fm
