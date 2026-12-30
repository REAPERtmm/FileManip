#include <image/bmp/decoder_bmp.h>

#include <new>
#include <stdexcept>
#include <utility>

#include <helper/bit_helper.h>

namespace fm
{
    Decoder_BMP::Decoder_BMP(BaseFile& file, const Header_BMP& header, const Palette_BMP& palette) : m_file(file), m_header(header), m_palette(palette)
    {
    }

    EFileError Decoder_BMP::Decode(ImageData& output)
    {
        const EFileError error = (m_header.UseRLE4() || m_header.UseRLE8() ? DecodeRLE() : DecodeRaw());
        if (error != EFileError::OK)
            return error;

        output = ImageData(m_header.GetWidth(), m_header.GetHeight(), std::move(m_pixels));
        return EFileError::OK;
    }

    void Decoder_BMP::SetPixel(uint64_t x, uint64_t y, const ColorRGBA32f& color)
    {
        const uint64_t width  = m_header.GetWidth();
        const uint64_t height = m_header.GetHeight();
        if (x >= width || y >= height)
            return;

        // Les lignes d'un BMP sont en général stockées de bas en haut
        const uint64_t output_y        = m_header.IsTopDown() ? y : height - 1 - y;
        m_pixels[output_y * width + x] = color;
    }

    void Decoder_BMP::SetPixelFromPalette(uint64_t x, uint64_t y, uint64_t palette_index)
    {
        if (palette_index < m_palette.colors.size())
            SetPixel(x, y, m_palette.colors[palette_index]);
    }

    EFileError Decoder_BMP::DecodeRaw()
    {
        // Chaque ligne est alignée sur 4 octets
        const uint64_t bytes_per_row = (static_cast<uint64_t>(m_header.GetWidth()) * m_header.GetBitsPerPixel() + 31) / 32 * 4;
        const uint64_t height        = m_header.GetHeight();
        const uint64_t file_size     = m_file.GetFileByteSize();
        if (m_header.dataOffset > file_size || height > (file_size - m_header.dataOffset) / bytes_per_row)
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);

        m_pixels.assign(height * m_header.GetWidth(), { 0.0f, 0.0f, 0.0f, 1.0f });

        std::vector<uint8_t> row(bytes_per_row);
        for (uint64_t y = 0; y < height; ++y)
        {
            const EFileError error = m_file.Read(row.data(), bytes_per_row, m_header.dataOffset + y * bytes_per_row);
            if (error != EFileError::OK)
                return error;

            if (m_header.GetBitsPerPixel() <= 8)
                DecodeRowPalette(row.data(), y);
            else if (m_header.useMask)
                DecodeRowMask(row.data(), y);
            else
                DecodeRowBGR(row.data(), y);
        }
        return EFileError::OK;
    }

    void Decoder_BMP::DecodeRowPalette(const uint8_t* row, uint64_t y)
    {
        const uint32_t bits_per_pixel = m_header.GetBitsPerPixel();
        const uint32_t pixel_per_byte = 8 / bits_per_pixel;
        const uint32_t mask           = (1u << bits_per_pixel) - 1;

        for (uint32_t x = 0; x < m_header.GetWidth(); ++x)
        {
            // Le premier pixel est dans les bits de poids fort
            const uint32_t shift = 8 - bits_per_pixel * (x % pixel_per_byte + 1);
            SetPixelFromPalette(x, y, row[x / pixel_per_byte] >> shift & mask);
        }
    }

    void Decoder_BMP::DecodeRowMask(const uint8_t* row, uint64_t y)
    {
        const uint32_t byte_per_pixel = m_header.GetBitsPerPixel() / 8;
        const bool has_alpha          = m_header.HasAlpha();

        for (uint32_t x = 0; x < m_header.GetWidth(); ++x)
        {
            uint32_t raw = 0;
            for (uint32_t i = 0; i < byte_per_pixel; ++i)
            {
                raw |= static_cast<uint32_t>(row[i]) << (8 * i);
            }
            row += byte_per_pixel;

            SetPixel(x, y, { ApplyMask(raw, m_header.mask[0]), ApplyMask(raw, m_header.mask[1]), ApplyMask(raw, m_header.mask[2]), has_alpha ? ApplyMask(raw, m_header.mask[3]) : 1.0f });
        }
    }

    void Decoder_BMP::DecodeRowBGR(const uint8_t* row, uint64_t y)
    {
        // En 32 bits, le quatrième octet est réservé
        const uint32_t byte_per_pixel = m_header.GetBitsPerPixel() / 8;

        for (uint32_t x = 0; x < m_header.GetWidth(); ++x)
        {
            SetPixel(x, y, { static_cast<float>(row[2]) / 255.0f, static_cast<float>(row[1]) / 255.0f, static_cast<float>(row[0]) / 255.0f, 1.0f });
            row += byte_per_pixel;
        }
    }

    EFileError Decoder_BMP::DecodeRLE()
    {
        // La taille compressée ne permet pas de borner les dimensions
        try
        {
            m_pixels.assign(static_cast<uint64_t>(m_header.GetWidth()) * m_header.GetHeight(), { 0.0f, 0.0f, 0.0f, 1.0f });
        }
        catch (const std::bad_alloc&)
        {
            return HANDLE_ERROR(EFileError::NO_MEMORY);
        }
        catch (const std::length_error&)
        {
            return HANDLE_ERROR(EFileError::NO_MEMORY);
        }

        const bool is_rle4 = m_header.UseRLE4();
        uint64_t seeker    = m_header.dataOffset;
        uint64_t x         = 0;
        uint64_t y         = 0;

        while (true)
        {
            uint8_t tuple[2];
            EFileError error = m_file.Read(tuple, 2, seeker);
            if (error != EFileError::OK)
                return error;
            seeker += 2;

            if (tuple[0] > 0)
            {
                // Répétition : une couleur en RLE8, deux en alternance en RLE4
                const uint8_t first  = is_rle4 ? tuple[1] >> 4 : tuple[1];
                const uint8_t second = is_rle4 ? tuple[1] & 0x0f : tuple[1];
                for (uint32_t i = 0; i < tuple[0]; ++i)
                {
                    SetPixelFromPalette(x++, y, i % 2 == 0 ? first : second);
                }
                continue;
            }

            switch (tuple[1])
            {
                case 0x00: // fin de ligne
                {
                    x = 0;
                    y++;
                    break;
                }
                case 0x01: // fin de l'image
                {
                    return EFileError::OK;
                }
                case 0x02: // déplacement
                {
                    uint8_t delta[2];
                    error = m_file.Read(delta, 2, seeker);
                    if (error != EFileError::OK)
                        return error;
                    seeker += 2;

                    x += delta[0];
                    y += delta[1];
                    break;
                }
                default: // pixels bruts, alignés sur 2 octets
                {
                    const uint32_t pixel_count = tuple[1];
                    const uint32_t byte_count  = is_rle4 ? (pixel_count + 1) / 2 : pixel_count;
                    uint8_t values[255];
                    error = m_file.Read(values, byte_count, seeker);
                    if (error != EFileError::OK)
                        return error;
                    seeker += byte_count + byte_count % 2;

                    for (uint32_t i = 0; i < pixel_count; ++i)
                    {
                        if (is_rle4)
                            SetPixelFromPalette(x++, y, i % 2 == 0 ? values[i / 2] >> 4 : values[i / 2] & 0x0f);
                        else
                            SetPixelFromPalette(x++, y, values[i]);
                    }
                    break;
                }
            }
        }
    }

    float Decoder_BMP::ApplyMask(uint32_t pixel, uint32_t mask)
    {
        if (mask == 0)
            return 0.0f;
        const uint32_t shift = BitHelper::CountTrailingZeros(mask);
        return static_cast<float>(static_cast<double>((pixel & mask) >> shift) / static_cast<double>(mask >> shift));
    }
} // namespace fm
