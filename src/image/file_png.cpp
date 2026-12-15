#include <image/file_png.h>


namespace fm
{
    bool FileData_PNG::CheckHeaderValid()
    {
        if (m_header.signature ^ PNG_SIGNATURE)
            return false;

        uint32_t png_as_uint32 = *static_cast<uint32_t*>(static_cast<void*>(m_header.png));
        png_as_uint32 &= 0x00ffffff;
        if (png_as_uint32 ^ PNG)
            return false;

        return true;
    }


    bool FileData_PNG::Extract()
    {
        uint64_t seeker = 0;
        if (mp_file->Read(&m_header, 8, seeker) != EFileError::OK)
            return true;
        seeker += 8;
        if (CheckHeaderValid() == false)
            return true;

        while (mp_file->EndOfFile(seeker) == false)
        {
            FileChunkHeader_PNG chunk{};
            if (mp_file->Read(&chunk, 8, seeker) != EFileError::OK)
                return true;
            seeker += 8;

            chunk.dataSize = BitHelper::InverseEndianness(&chunk.dataSize);

            auto* data = new uint8_t[chunk.dataSize];
            if (mp_file->Read(data, chunk.dataSize, seeker) != EFileError::OK)
                return true;
            seeker += chunk.dataSize;

            if (mp_file->Read(&chunk.crc, 4, seeker) != EFileError::OK)
                return true;
            seeker += 4;
            chunk.crc = BitHelper::InverseEndianness(&chunk.crc);

            uint32_t crc = ChecksumHelper::UpdateCRC32(chunk.chunkType, 4);
            crc          = ChecksumHelper::UpdateCRC32(data, chunk.dataSize, crc);
            crc          = ChecksumHelper::FinalizeCRC32(crc);

            if (crc != chunk.crc)
            {
                delete[] data;
                continue;
            }

            const auto chunk_extract_func = CHUNK_EXTRACT_FUNC_TABLE.find(chunk.chunkTypeEnum);
            if (chunk_extract_func != CHUNK_EXTRACT_FUNC_TABLE.end())
            {
                chunk_extract_func->second(*this, data, chunk.dataSize);
            }

            m_chunksHeader.push_back(chunk);
            delete[] data;
        }


        return false;
    }

    void FileData_PNG::ExtractChunkIHDR(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        std::memcpy(&png_data.m_ihdr, data, std::min<uint64_t>(sizeof(FileChunkPNG_IHDR), data_size));
        png_data.m_ihdr.width  = static_cast<int32_t>(BitHelper::InverseEndianness(
            BitHelper::PointerCast<uint32_t>(&png_data.m_ihdr.width)));
        png_data.m_ihdr.height = static_cast<int32_t>(BitHelper::InverseEndianness(
            BitHelper::PointerCast<uint32_t>(&png_data.m_ihdr.height)));
    }

    void FileData_PNG::ExtractChunkPLTE(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        auto* plte = new FileChunkPNG_PLTE();
        plte->palette.resize(data_size / 3);
        std::memcpy(plte->palette.data(), data, data_size);
        png_data.mp_plte = plte;
    }

    void FileData_PNG::ExtractChunkIDAT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        // TODO:
        std::cout << "IDAT found but no implementation to read it !" << std::endl;
    }

    void FileData_PNG::ExtractChunkIEND(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
    }

    void FileData_PNG::ExtractChunkTRNS(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        auto* trns      = new FileChunkPNG_TRNS();
        trns->colorType = png_data.m_ihdr.colorType;

        if (trns->colorType == EColorType_PNG::GRAYSCALE)
        {
            std::memcpy(&trns->grayValue, data, 2);
        }
        else if (trns->colorType == EColorType_PNG::TRUE_COLOR)
        {
            std::memcpy(&trns->rgbValue, data, sizeof(ColorRGB16u));
        }
        else if (trns->colorType == EColorType_PNG::INDEXED)
        {
            trns->paletteIndices.resize(data_size);
            std::memcpy(trns->paletteIndices.data(), data, data_size);
        }
        else
        {
            std::cerr << "Invalid Color Type (" << static_cast<uint8_t>(trns->colorType) << ") in tRNS" << std::endl;
            delete trns;
            return;
        }

        png_data.mp_trns = trns;
    }

    void FileData_PNG::ExtractChunkGAMA(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        auto* gama = new FileChunkPNG_GAMA();
        std::memcpy(&gama->gamma, data, 4);
        png_data.mp_gama = gama;
    }

    void FileData_PNG::ExtractChunkCHRM(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        auto* chrm = new FileChunkPNG_CHRM();
        std::memcpy(&chrm->whitePointX, data, 4 * 8);
        png_data.mp_chrm = chrm;
    }

    void FileData_PNG::ExtractChunkSRGB(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        auto* srgb = new FileChunkPNG_SRGB();
        std::memcpy(&srgb->intent, data, 1);
        png_data.mp_srgb = srgb;
    }

    void FileData_PNG::ExtractChunkICCP(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        auto* iccp      = new FileChunkPNG_ICCP();
        uint64_t seeker = 0;
        BitReader r;
        r.Reset(data);
        iccp->profileName = r.ReadAsString();
        seeker += iccp->profileName.size();
        iccp->compressionMethod = data[seeker];
        seeker++;
        const uint64_t profile_size = data_size - seeker;
        iccp->compressedProfile.resize(profile_size);

        std::memcpy(iccp->compressedProfile.data(), data + seeker, profile_size);
        png_data.mp_iccp = iccp;
    }

    void FileData_PNG::ExtractChunkTEXT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        png_data.m_text.push_back({});
        FileChunkPNG_TEXT& text = png_data.m_text.back();
        uint64_t seeker         = 0;
        BitReader r;
        r.Reset(data);
        text.keyword = r.ReadAsString();
        seeker += text.keyword.size();
        text.text.resize(data_size - seeker);
        std::memcpy(text.text.data(), data + seeker, data_size - seeker);
    }

    void FileData_PNG::ExtractChunkZTXT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        png_data.m_ztxt.push_back({});
        FileChunkPNG_ZTXT& ztxt = png_data.m_ztxt.back();
        uint64_t seeker         = 0;
        BitReader r;
        r.Reset(data);
        ztxt.keyword = r.ReadAsString();
        seeker += ztxt.keyword.size();
        ztxt.compressionMethod = data[seeker];
        seeker++;
        ztxt.compressedText.resize(data_size - seeker);
        std::memcpy(ztxt.compressedText.data(), data + seeker, data_size - seeker);
    }

    void FileData_PNG::ExtractChunkITXT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        // TODO:
        std::cout << "iTXt found but no implementation to read it !" << std::endl;
    }

    void FileData_PNG::ExtractChunkBKGD(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        auto* bkgd      = new FileChunkPNG_BKGD();
        bkgd->colorType = png_data.m_ihdr.colorType;

        if (bkgd->colorType == EColorType_PNG::GRAYSCALE || bkgd->colorType == EColorType_PNG::GRAYSCALE_ALPHA)
        {
            std::memcpy(&bkgd->grayValue, data, 2);
        }
        else if (bkgd->colorType == EColorType_PNG::TRUE_COLOR || bkgd->colorType == EColorType_PNG::TRUE_COLOR_ALPHA)
        {
            std::memcpy(&bkgd->rgbValue, data, sizeof(ColorRGB16u));
        }
        else if (bkgd->colorType == EColorType_PNG::INDEXED)
        {
            std::memcpy(&bkgd->paletteIndex, data, 1);
        }
        else
        {
            std::cerr << "Invalid Color Type (" << static_cast<uint8_t>(bkgd->colorType) << ") in bKGD" << std::endl;
            delete bkgd;
            return;
        }

        png_data.mp_bkgd = bkgd;
    }

    void FileData_PNG::ExtractChunkPHYS(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        auto* phys = new FileChunkPNG_PHYS();
        std::memcpy(&phys->pixelPerUnitX, data, 9);
        png_data.mp_phys = phys;
    }

    void FileData_PNG::ExtractChunkSBIT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        auto* sbit      = new FileChunkPNG_SBIT();
        sbit->colorType = png_data.m_ihdr.colorType;

        uint32_t to_read;
        switch (sbit->colorType)
        {
            case EColorType_PNG::GRAYSCALE:
                to_read = 1;
                break;
            case EColorType_PNG::GRAYSCALE_ALPHA:
                to_read = 2;
                break;
            case EColorType_PNG::TRUE_COLOR:
            case EColorType_PNG::INDEXED:
                to_read = 3;
                break;
            case EColorType_PNG::TRUE_COLOR_ALPHA:
                to_read = 4;
                break;
            default:
                std::cerr << "Invalid Color Type (" << static_cast<uint8_t>(sbit->colorType) << ") in bKGD" << std::endl;
                delete sbit;
                return;
        }
        std::memcpy(&sbit->grayValue, data, to_read);
        png_data.mp_sbit = sbit;
    }

    void FileData_PNG::ExtractChunkSPLT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        png_data.m_splt.push_back({});
        FileChunkPNG_SPLT& splt = png_data.m_splt.back();
        uint64_t seeker         = 0;
        BitReader r;
        r.Reset(data);
        splt.name = r.ReadAsString();
        seeker += splt.name.size();
        splt.sampleDepth = data[seeker];
        seeker++;
        const uint32_t entry_size   = splt.sampleDepth / 2 + 2;
        const uint32_t entries_size = data_size - seeker;
        splt.entryCount             = entries_size / entry_size;
        splt.pEntries               = new uint8_t[entries_size];
        std::memcpy(splt.pEntries, data + seeker, entries_size);
    }

    void FileData_PNG::ExtractChunkHIST(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        if (png_data.mp_plte == nullptr)
            return;
        auto* hist  = new FileChunkPNG_HIST();
        hist->pPLTE = png_data.mp_plte;

        hist->frequencies.resize(data_size / 2);
        std::memcpy(hist->frequencies.data(), data, data_size);

        png_data.mp_hist = hist;
    }

    void FileData_PNG::ExtractChunkTIME(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size)
    {
        auto* time = new FileChunkPNG_TIME();
        std::memcpy(time, data, 7);
        png_data.mp_time = time;
    }
} // namespace fm
