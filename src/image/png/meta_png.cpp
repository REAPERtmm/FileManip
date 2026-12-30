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
        gamma = BitHelper::ReadBigEndian32(data);
        return true;
    }

    bool Chunk_CHRM::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size != 32)
            return false;
        whitePointX = BitHelper::ReadBigEndian32(data);
        whitePointY = BitHelper::ReadBigEndian32(data + 4);
        redPointX   = BitHelper::ReadBigEndian32(data + 8);
        redPointY   = BitHelper::ReadBigEndian32(data + 12);
        greenPointX = BitHelper::ReadBigEndian32(data + 16);
        greenPointY = BitHelper::ReadBigEndian32(data + 20);
        bluePointX  = BitHelper::ReadBigEndian32(data + 24);
        bluePointY  = BitHelper::ReadBigEndian32(data + 28);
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
        switch (color_type)
        {
            case EColorType_PNG::GRAYSCALE:
            case EColorType_PNG::GRAYSCALE_ALPHA:
                if (data_size != 2)
                    return false;
                value = BitHelper::ReadBigEndian16(data);
                return true;
            case EColorType_PNG::TRUE_COLOR:
            case EColorType_PNG::TRUE_COLOR_ALPHA:
                if (data_size != 6)
                    return false;
                value = ColorRGB16u{ BitHelper::ReadBigEndian16(data), BitHelper::ReadBigEndian16(data + 2), BitHelper::ReadBigEndian16(data + 4) };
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
        pixelPerUnitX = BitHelper::ReadBigEndian32(data);
        pixelPerUnitY = BitHelper::ReadBigEndian32(data + 4);
        unit          = static_cast<EPhysicalUnit_PNG>(data[8]);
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

        const uint8_t* entry        = data + name_size + 1;
        const uint64_t entry_size   = sampleDepth == 8 ? 6 : 10;
        const uint64_t entries_size = data_size - name_size - 1;
        if (entries_size % entry_size != 0)
            return false;

        entries.reserve(entries_size / entry_size);
        for (uint64_t i = 0; i < entries_size; i += entry_size, entry += entry_size)
        {
            if (sampleDepth == 8)
                entries.push_back({ { entry[0], entry[1], entry[2], entry[3] }, BitHelper::ReadBigEndian16(entry + 4) });
            else
                entries.push_back({ { BitHelper::ReadBigEndian16(entry), BitHelper::ReadBigEndian16(entry + 2), BitHelper::ReadBigEndian16(entry + 4), BitHelper::ReadBigEndian16(entry + 6) }, BitHelper::ReadBigEndian16(entry + 8) });
        }
        return true;
    }

    bool Chunk_HIST::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size % 2 != 0)
            return false;
        frequencies.reserve(data_size / 2);
        for (uint32_t i = 0; i < data_size; i += 2)
            frequencies.push_back(BitHelper::ReadBigEndian16(data + i));
        return true;
    }

    bool Chunk_TIME::Read(const uint8_t* data, uint32_t data_size)
    {
        if (data_size != 7)
            return false;
        year   = BitHelper::ReadBigEndian16(data);
        month  = data[2];
        day    = data[3];
        hour   = data[4];
        minute = data[5];
        second = data[6];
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
