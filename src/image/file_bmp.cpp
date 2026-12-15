#include <image/file_bmp.h>


namespace fm
{
    uint32_t FileHeader_BMP::GetWidth() const
    {
        if (IsCoreHeader())
            return abs(pCoreHeader->width);
        if (IsInfoHeader() >= 1)
            return abs(pInfoHeader->infoV1.width);
        return 0;
    }

    uint32_t FileHeader_BMP::GetHeight() const
    {
        if (IsCoreHeader())
            return abs(pCoreHeader->height);
        if (IsInfoHeader() >= 1)
            return abs(pInfoHeader->infoV1.height);
        return 0;
    }

    uint16_t FileHeader_BMP::GetPlanes() const
    {
        if (IsCoreHeader())
            return pCoreHeader->planes;
        if (IsInfoHeader() >= 1)
            return pInfoHeader->infoV1.planes;
        return 0;
    }

    uint16_t FileHeader_BMP::GetBitsPerPixel() const
    {
        if (IsCoreHeader())
            return pCoreHeader->bitsPerPixel;
        if (IsInfoHeader() >= 1)
            return pInfoHeader->infoV1.bitsPerPixel;
        return 0;
    }

    bool FileHeader_BMP::IsCoreHeader() const
    {
        return pCoreHeader != nullptr;
    }

    uint8_t FileHeader_BMP::IsInfoHeader() const
    {
        if (pInfoHeader == nullptr)
            return 0;
        return pInfoHeader->version;
    }

    uint64_t FileData_BMP::ExtractCoreHeader(uint64_t start)
    {
        m_header.pCoreHeader = new FileCOREHeader_BMP();

        mp_file->Read(m_header.pCoreHeader, sizeof(FileCOREHeader_BMP), start);
        start += sizeof(FileCOREHeader_BMP);

        return start;
    }

    uint64_t FileData_BMP::ExtractInfoHeader(uint64_t start)
    {
        m_header.pInfoHeader = new FileINFOHeader_BMP();

        // Read v1
        mp_file->Read(&m_header.pInfoHeader->infoV1, sizeof(FileINFOv1Header_BMP), start);
        start += sizeof(FileINFOv1Header_BMP);
        m_header.pInfoHeader->version = 1;
        if (m_header.headerSize < FileINFOHeader_BMP::OFFSET_BY_VERSION[1])
            return start;

        // Read v2
        mp_file->Read(&m_header.pInfoHeader->infoV2, sizeof(FileINFOv2Header_BMP), start);
        start += sizeof(FileINFOv2Header_BMP);
        m_header.pInfoHeader->version = 2;
        if (m_header.headerSize < FileINFOHeader_BMP::OFFSET_BY_VERSION[2])
            return start;

        // Read v3
        mp_file->Read(&m_header.pInfoHeader->infoV3, sizeof(FileINFOv3Header_BMP), start);
        start += sizeof(FileINFOv3Header_BMP);
        m_header.pInfoHeader->version = 3;
        if (m_header.headerSize < FileINFOHeader_BMP::OFFSET_BY_VERSION[3])
            return start;

        // Read v4
        mp_file->Read(&m_header.pInfoHeader->infoV4, sizeof(FileINFOv4Header_BMP), start);
        start += sizeof(FileINFOv4Header_BMP);
        m_header.pInfoHeader->version = 4;
        if (m_header.headerSize < FileINFOHeader_BMP::OFFSET_BY_VERSION[4])
            return start;

        // Read v5
        mp_file->Read(&m_header.pInfoHeader->infoV5, sizeof(FileINFOv5Header_BMP), start);
        start += sizeof(FileINFOv5Header_BMP);
        m_header.pInfoHeader->version = 5;
        return start;
    }

    uint64_t FileData_BMP::ExtractMask(uint64_t start)
    {
        if (m_header.IsInfoHeader() == 1)
        {
            if (m_header.pInfoHeader->infoV1.compression == 3)
            {
                mp_file->Read(m_header.mask, 12, start);
                start += 12;
                m_header.useMask = true;
            }
            if (m_header.pInfoHeader->infoV1.compression == 6)
            {
                mp_file->Read(m_header.mask, 16, start);
                start += 16;
                m_header.useMask = true;
            }
        }
        return start;
    }

    uint64_t FileData_BMP::ExtractColorMap(uint64_t start)
    {
        if (m_header.GetBitsPerPixel() <= 8)
        {
            if (m_header.IsCoreHeader())
            {
                m_header.colorMap.bytePerColor = 3;
                m_header.colorMap.numColor     = static_cast<uint32_t>(pow(2.0f, m_header.GetBitsPerPixel()));
            }
            else
            {
                m_header.colorMap.bytePerColor = 4;
                m_header.colorMap.numColor     = (m_header.pInfoHeader->infoV1.numColorInPalette == 0
                                                      ? static_cast<uint32_t>(pow(2.0f, m_header.GetBitsPerPixel()))
                                                      : m_header.pInfoHeader->infoV1.numColorInPalette);
            }
            m_header.colorMap.pColorMap = new uint8_t[m_header.colorMap.bytePerColor * m_header.colorMap.numColor];
            mp_file->Read(m_header.colorMap.pColorMap, m_header.colorMap.bytePerColor * m_header.colorMap.numColor,
                          start);
            start += m_header.colorMap.bytePerColor * m_header.colorMap.numColor;
        }
        return start;
    }

    uint64_t FileData_BMP::ExtractProfileICC(uint64_t start)
    {
        if (m_header.pInfoHeader != nullptr && m_header.pInfoHeader->version >= 4)
        {
            if (m_header.pInfoHeader->infoV4.colorSpaceType == EFileColorSpaceType_BMP::PROFILE_EMBEDDED)
            {
                m_header.iccProfile.profileDataSize = m_header.pInfoHeader->infoV5.profileSize;
                m_header.iccProfile.pProfileData    = new uint8_t[m_header.iccProfile.profileDataSize];
                mp_file->Read(m_header.iccProfile.pProfileData, m_header.iccProfile.profileDataSize, start);
                start += m_header.iccProfile.profileDataSize;
            }
            else if (m_header.pInfoHeader->infoV4.colorSpaceType == EFileColorSpaceType_BMP::PROFILE_LINKED)
            {
                uint32_t size = 0;
                char c;
                do
                {
                    if (mp_file->EndOfFile(start + size))
                    {
                        m_header.iccProfile.profileDataSize = 0;
                        return start;
                    }
                    mp_file->Read(&c, 1, start + size);
                    size++;
                } while (c != '\0');
                m_header.iccProfile.profileDataSize = size;
                m_header.iccProfile.pLinkedPath     = new char[size];
                mp_file->Read(m_header.iccProfile.pLinkedPath, size, start);
                start += size;
            }
        }
        return start;
    }

    void FileData_BMP::ExtractRawData(uint64_t start)
    {
        m_bytesPerRow     = static_cast<uint16_t>(static_cast<float>(m_header.GetWidth() * m_header.GetBitsPerPixel() + 31) / 32.0f) * 4;
        m_usedBytesPerRow = static_cast<uint16_t>(
            static_cast<float>(m_header.GetWidth() * m_header.GetBitsPerPixel()) / 8.0f);
        m_dataSize = m_header.GetHeight() * m_bytesPerRow;
        mp_rawData = new uint8_t[m_dataSize];
        mp_file->Read(mp_rawData, m_dataSize, start);
    }

    void FileData_BMP::ConvertRawToPixelsColorMap() const
    {
        uint8_t pixel_per_byte = 8 / m_header.GetBitsPerPixel();
        uint8_t padding        = m_bytesPerRow - m_usedBytesPerRow;
        uint8_t* byte          = mp_rawData;

        for (uint32_t y = 0; y < m_header.GetHeight(); ++y)
        {
            uint32_t x = 0;
            for (uint32_t i = 0; i < m_usedBytesPerRow; ++i)
            {
                uint8_t mask = BitHelper::CreateLeftMask(m_header.GetBitsPerPixel()); // ex. bpp = 2 => 11000000

                for (uint32_t j = 0; j < pixel_per_byte; ++j)
                {
                    ColorBGRA8u& pixel      = mp_pixels[y * m_header.GetWidth() + x + j];
                    uint8_t color_map_index = (*byte & mask) >> BitHelper::CountTrailingZeros(mask);
                    mask >>= m_header.GetBitsPerPixel();
                    memcpy(&pixel, m_header.colorMap.pColorMap + color_map_index * m_header.colorMap.bytePerColor,
                           m_header.colorMap.bytePerColor);
                }

                x += pixel_per_byte;
                byte++;
            }
            byte += padding;
        }
    }

    void FileData_BMP::ConvertRawToPixelsMask() const
    {
        uint8_t byte_per_pixel = m_header.GetBitsPerPixel() / 8;
        uint8_t padding        = m_bytesPerRow - m_usedBytesPerRow;
        uint8_t* byte          = mp_rawData;

        for (uint32_t y = 0; y < m_header.GetHeight(); ++y)
        {
            for (uint32_t x = 0; x < m_header.GetWidth(); ++x)
            {
                ColorBGRA8u& pixel = mp_pixels[m_header.GetWidth() * y + x];

                uint32_t raw = 0;
                for (uint8_t i = 0; i < byte_per_pixel; ++i)
                {
                    uint32_t value = byte[i] << (8 * i);
                    raw += value;
                }

                pixel.r = ApplyMaskToPixel(raw, m_header.mask[0]);
                pixel.g = ApplyMaskToPixel(raw, m_header.mask[1]);
                pixel.b = ApplyMaskToPixel(raw, m_header.mask[2]);
                pixel.a = ApplyMaskToPixel(raw, m_header.mask[3]);

                byte += byte_per_pixel;
            }
            byte += padding;
        }
    }

    void FileData_BMP::ConvertRawToPixels() const
    {
        uint8_t byte_per_pixel = m_header.GetBitsPerPixel() / 8;
        uint8_t padding        = m_bytesPerRow - m_usedBytesPerRow;
        uint8_t* byte          = mp_rawData;

        for (uint32_t y = 0; y < m_header.GetHeight(); ++y)
        {
            for (uint32_t x = 0; x < m_header.GetWidth(); ++x)
            {
                ColorBGRA8u& pixel = mp_pixels[m_header.GetWidth() * y + x];
                memcpy(&pixel, byte, byte_per_pixel);
                byte += byte_per_pixel;
            }
            byte += padding;
        }
    }

    bool FileData_BMP::UseRLE4() const
    {
        return m_header.GetBitsPerPixel() == 4 && m_header.pInfoHeader->infoV1.compression == 2;
    }

    bool FileData_BMP::UseRLE8() const
    {
        return m_header.GetBitsPerPixel() == 8 && m_header.pInfoHeader->infoV1.compression == 1;
    }

    void FileData_BMP::ExtractPixels(uint64_t start)
    {
        ExtractRawData(start);

        mp_pixels = new ColorBGRA8u[m_header.GetWidth() * m_header.GetHeight()];
        if (m_header.GetBitsPerPixel() <= 8)
        {
            ConvertRawToPixelsColorMap();
        }
        else
        {
            if (m_header.useMask)
            {
                ConvertRawToPixelsMask();
            }
            else
            {
                ConvertRawToPixels();
            }
        }

        delete[] mp_rawData;
        mp_rawData = nullptr;
    }

    void FileData_BMP::ExtractPixelsRLE4(uint64_t start)
    {
        mp_pixels           = new ColorBGRA8u[m_header.GetWidth() * m_header.GetHeight()];
        ColorBGRA8u* pixel  = mp_pixels;
        uint32_t byte_index = 0;

        while (true)
        {
            uint8_t tuple[2];
            mp_file->Read(tuple, 2, start + byte_index);
            byte_index += 2;

            if (tuple[0] > 0)
            {
                uint8_t value1 = tuple[1] >> 4;
                uint8_t value2 = tuple[1] & 0x0f;

                bool use_value1 = true;
                for (uint8_t i = 0; i < tuple[0]; ++i)
                {
                    uint8_t used_value = use_value1 ? value1 : value2;
                    memcpy(pixel, m_header.colorMap.pColorMap + used_value * m_header.colorMap.bytePerColor,
                           m_header.colorMap.bytePerColor);
                    pixel++;
                    use_value1 = !use_value1;
                }
            }
            else
            {
                switch (tuple[1])
                {
                    case 0x00:
                    {
                        break;
                    }
                    case 0x01:
                    {
                        return;
                    }
                    case 0x02:
                    {
                        uint8_t delta[2];
                        mp_file->Read(delta, 2, start + byte_index);
                        byte_index += 2;

                        pixel += delta[1] * m_header.GetWidth() + delta[0];
                        break;
                    }
                    default:
                    {
                        uint8_t nb_byte         = (tuple[1] + 1) / 2;
                        bool has_nibble_padding = tuple[1] % 2 == 1;
                        bool has_padding        = nb_byte % 2 == 1;

                        for (uint8_t i = 0; i < nb_byte; ++i)
                        {
                            uint8_t color_map_index;
                            mp_file->Read(&color_map_index, 1, start + byte_index);
                            byte_index++;
                            uint8_t color_map_index1 = color_map_index >> 4;
                            uint8_t color_map_index2 = color_map_index & 0x0f;

                            memcpy(pixel,
                                   m_header.colorMap.pColorMap + color_map_index1 * m_header.colorMap.bytePerColor,
                                   m_header.colorMap.bytePerColor);
                            pixel++;
                            if (i < nb_byte - 1 || !has_nibble_padding)
                            {
                                memcpy(pixel,
                                       m_header.colorMap.pColorMap + color_map_index2 * m_header.colorMap.bytePerColor,
                                       m_header.colorMap.bytePerColor);
                                pixel++;
                            }
                        }

                        if (has_padding)
                        {
                            byte_index++;
                        }
                        break;
                    }
                }
            }
        }
    }

    void FileData_BMP::ExtractPixelsRLE8(uint64_t start)
    {
        mp_pixels           = new ColorBGRA8u[m_header.GetWidth() * m_header.GetHeight()];
        ColorBGRA8u* pixel  = mp_pixels;
        uint32_t byte_index = 0;

        while (true)
        {
            uint8_t tuple[2];
            mp_file->Read(tuple, 2, start + byte_index);
            byte_index += 2;

            if (tuple[0] > 0)
            {
                for (uint8_t i = 0; i < tuple[0]; ++i)
                {
                    memcpy(pixel, m_header.colorMap.pColorMap + tuple[1] * m_header.colorMap.bytePerColor,
                           m_header.colorMap.bytePerColor);
                    pixel++;
                }
            }
            else
            {
                switch (tuple[1])
                {
                    case 0x00:
                    {
                        break;
                    }
                    case 0x01:
                    {
                        return;
                    }
                    case 0x02:
                    {
                        uint8_t delta[2];
                        mp_file->Read(delta, 2, start + byte_index);
                        byte_index += 2;

                        pixel += delta[1] * m_header.GetWidth() + delta[0];
                        break;
                    }
                    default:
                    {
                        bool has_padding = tuple[1] % 2 == 1;

                        for (uint8_t i = 0; i < tuple[1]; ++i)
                        {
                            uint8_t color_map_index;
                            mp_file->Read(&color_map_index, 1, start + byte_index);
                            byte_index++;

                            memcpy(pixel,
                                   m_header.colorMap.pColorMap + color_map_index * m_header.colorMap.bytePerColor,
                                   m_header.colorMap.bytePerColor);
                            pixel++;
                        }

                        if (has_padding)
                        {
                            byte_index++;
                        }
                        break;
                    }
                }
            }
        }
    }


    uint8_t FileData_BMP::ApplyMaskToPixel(uint32_t pixel, uint32_t mask)
    {
        if (mask == 0)
            return 0;
        uint8_t shift      = fm::BitHelper::CountTrailingZeros(mask);
        uint8_t bit_width  = fm::BitHelper::CountSetBits(mask);
        uint32_t raw_value = (pixel & mask) >> shift;
        return fm::BitHelper::ScaleTo255(raw_value, bit_width);
    }

    bool FileData_BMP::Extract()
    {
        uint64_t seeker = 0;

        constexpr uint64_t BMP_HEADER_BYTE_SIZE = 18;
        mp_file->Read(&m_header, BMP_HEADER_BYTE_SIZE, seeker);
        m_header.signature = static_cast<EFileSignature_BMP>(BitHelper::InverseEndianness(
            BitHelper::PointerCast<uint16_t>(&m_header.signature)));
        seeker += BMP_HEADER_BYTE_SIZE;
        if (m_header.headerSize == 12)
        {
            seeker = ExtractCoreHeader(seeker);
        }
        else
        {
            seeker = ExtractInfoHeader(seeker);
        }

        // mask (if exist)
        seeker = ExtractMask(seeker);

        // read color map (if exist)
        seeker = ExtractColorMap(seeker);

        // read icc profile (if exist)
        seeker = ExtractProfileICC(seeker);

        seeker = m_header.dataOffset;
        if (m_header.IsInfoHeader())
        {
            if (UseRLE8())
            {
                ExtractPixelsRLE8(seeker);
            }
            else if (UseRLE4())
            {
                ExtractPixelsRLE4(seeker);
            }
            else
            {
                ExtractPixels(seeker);
            }
        }
        else
        {
            ExtractPixels(seeker);
        }

        return false;
    }

    uint32_t FileData_BMP::GetType()
    {
        return static_cast<uint32_t>(EFileDataType::IMAGE);
    }
} // namespace fm
