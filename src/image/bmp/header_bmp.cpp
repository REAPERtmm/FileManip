#include <image/bmp/header_bmp.h>

#include <cstdlib>

#include <helper/bit_helper.h>

namespace fm
{
    uint32_t Header_BMP::GetWidth() const
    {
        if (IsCoreHeader())
            return abs(coreHeader->width);
        if (InfoHeaderVersion() >= 1)
            return abs(infoHeader->infoV1.width);
        return 0;
    }

    uint32_t Header_BMP::GetHeight() const
    {
        if (IsCoreHeader())
            return abs(coreHeader->height);
        if (InfoHeaderVersion() >= 1)
            return abs(infoHeader->infoV1.height);
        return 0;
    }

    uint16_t Header_BMP::GetPlanes() const
    {
        if (IsCoreHeader())
            return coreHeader->planes;
        if (InfoHeaderVersion() >= 1)
            return infoHeader->infoV1.planes;
        return 0;
    }

    uint16_t Header_BMP::GetBitsPerPixel() const
    {
        if (IsCoreHeader())
            return coreHeader->bitsPerPixel;
        if (InfoHeaderVersion() >= 1)
            return infoHeader->infoV1.bitsPerPixel;
        return 0;
    }

    uint32_t Header_BMP::GetCompression() const
    {
        if (InfoHeaderVersion() >= 1)
            return infoHeader->infoV1.compression;
        return 0;
    }

    bool Header_BMP::IsTopDown() const
    {
        return InfoHeaderVersion() >= 1 && infoHeader->infoV1.height < 0;
    }

    bool Header_BMP::HasAlpha() const
    {
        return useMask && mask[3] != 0;
    }

    bool Header_BMP::IsCoreHeader() const
    {
        return coreHeader.has_value();
    }

    uint8_t Header_BMP::InfoHeaderVersion() const
    {
        if (infoHeader.has_value() == false)
            return 0;
        return infoHeader->version;
    }

    bool Header_BMP::UseRLE4() const
    {
        return GetBitsPerPixel() == 4 && GetCompression() == 2;
    }

    bool Header_BMP::UseRLE8() const
    {
        return GetBitsPerPixel() == 8 && GetCompression() == 1;
    }

    EFileError Header_BMP::Read(BaseFile& file, uint64_t& seeker)
    {
        *this = {};

        EFileError error = file.Read(static_cast<Preamble_BMP*>(this), sizeof(Preamble_BMP), seeker);
        if (error != EFileError::OK)
            return error;

        // Seul champ big endian du format
        ESignature_BMP file_signature{};
        BitReader reader;
        reader.Reset({ BitHelper::PointerCast<uint8_t>(&signature), sizeof(signature) });
        reader.Read(file_signature, EBitOrder::LSB_FIRST, EEndianness::BIG);
        signature = file_signature;
        seeker += sizeof(Preamble_BMP);

        switch (signature)
        {
            case ESignature_BMP::BM:
                break;
            case ESignature_BMP::BA:
            case ESignature_BMP::CI:
            case ESignature_BMP::CP:
            case ESignature_BMP::IC:
            case ESignature_BMP::PT:
                return HANDLE_ERROR(EFileError::NOT_SUPPORTED);
            default:
                return HANDLE_ERROR(EFileError::INVALID_FORMAT);
        }

        switch (headerSize)
        {
            case 12: // CORE
            case 40: // INFO v1 à v5
            case 52:
            case 56:
            case 108:
            case 124:
            case 64: // OS/2 v2
                break;
            default:
                return HANDLE_ERROR(EFileError::NOT_SUPPORTED);
        }

        error = (headerSize == 12 ? ReadCore(file, seeker) : ReadInfo(file, seeker));
        if (error != EFileError::OK)
            return error;

        error = CheckValid();
        if (error != EFileError::OK)
            return error;

        return ReadMask(file, seeker);
    }

    EFileError Header_BMP::ReadCore(BaseFile& file, uint64_t& seeker)
    {
        const EFileError error = file.Read(&coreHeader.emplace(), sizeof(HeaderCORE_BMP), seeker);
        seeker += sizeof(HeaderCORE_BMP);
        return error;
    }

    EFileError Header_BMP::ReadInfo(BaseFile& file, uint64_t& seeker)
    {
        HeaderINFO_BMP& info = infoHeader.emplace();

        // Chaque version complète la précédente
        struct Part
        {
            void* pDestination;
            uint64_t byteSize;
        };
        const Part parts[5] = {
            { &info.infoV1, sizeof(info.infoV1) },
            { &info.infoV2, sizeof(info.infoV2) },
            { &info.infoV3, sizeof(info.infoV3) },
            { &info.infoV4, sizeof(info.infoV4) },
            { &info.infoV5, sizeof(info.infoV5) },
        };

        for (uint8_t i = 0; i < 5; ++i)
        {
            // La v1 est toujours lue
            if (i > 0 && headerSize < HeaderINFO_BMP::OFFSET_BY_VERSION[i])
                break;

            const EFileError error = file.Read(parts[i].pDestination, parts[i].byteSize, seeker);
            if (error != EFileError::OK)
                return error;
            seeker += parts[i].byteSize;
            info.version = i + 1;
        }
        return EFileError::OK;
    }

    EFileError Header_BMP::ReadMask(BaseFile& file, uint64_t& seeker)
    {
        const uint32_t compression = GetCompression();
        if (compression == 3 || compression == 6)
        {
            useMask = true;
            if (InfoHeaderVersion() == 1)
            {
                // v1 : les masques suivent l'en-tête
                const uint64_t mask_size = (compression == 6 ? 16 : 12);
                const EFileError error   = file.Read(mask, mask_size, seeker);
                seeker += mask_size;
                return error;
            }

            // v2 et plus : les masques font partie de l'en-tête (alpha à partir de v3)
            mask[0] = infoHeader->infoV2.redMask;
            mask[1] = infoHeader->infoV2.greenMask;
            mask[2] = infoHeader->infoV2.blueMask;
            mask[3] = infoHeader->infoV3.alphaMask;
        }
        else if (GetBitsPerPixel() == 16)
        {
            // 16 bits sans masque : toujours 5-5-5
            useMask = true;
            mask[0] = 0x7C00;
            mask[1] = 0x03E0;
            mask[2] = 0x001F;
        }
        return EFileError::OK;
    }

    EFileError Header_BMP::CheckValid() const
    {
        if (GetWidth() == 0 || GetHeight() == 0)
            return HANDLE_ERROR(EFileError::INVALID_FORMAT);

        switch (GetBitsPerPixel())
        {
            case 1:
            case 2:
            case 4:
            case 8:
            case 16:
            case 24:
            case 32:
                break;
            default:
                return HANDLE_ERROR(EFileError::INVALID_FORMAT);
        }

        switch (GetCompression())
        {
            case 0:
                break;
            case 3:
            case 6:
                if (headerSize == 64) // OS/2 : 3 = Huffman, pas des masques
                    return HANDLE_ERROR(EFileError::NOT_SUPPORTED);
                // des masques n'ont de sens qu'en 16 ou 32 bits
                return (GetBitsPerPixel() == 16 || GetBitsPerPixel() == 32) ? EFileError::OK : HANDLE_ERROR(EFileError::INVALID_FORMAT);
            case 1:
                return UseRLE8() ? EFileError::OK : HANDLE_ERROR(EFileError::INVALID_FORMAT);
            case 2:
                return UseRLE4() ? EFileError::OK : HANDLE_ERROR(EFileError::INVALID_FORMAT);
            default: // JPEG ou PNG embarqué, CMYK
                return HANDLE_ERROR(EFileError::NOT_SUPPORTED);
        }

        return EFileError::OK;
    }
} // namespace fm
