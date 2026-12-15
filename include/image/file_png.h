#pragma once
#include <functional>
#include <vector>

#include <file/file_data.h>
#include <image/file_bmp.h>
#include <tool/checksum_helper.h>
#include <cstring>

namespace fm
{
    constexpr uint8_t PNG_SIGNATURE = 0x89;
    constexpr uint32_t PNG          = 0x00474E50;

#pragma pack(push, 1)

    struct FileHeader_PNG
    {
        uint8_t signature;
        uint8_t png[3];
        uint8_t crLf[2];
        uint8_t eofDos;
        uint8_t lf;
    };

    enum class EChunkType_PNG : uint32_t
    {
        IHDR = 0x52444849,
        PLTE = 0x45544C50,
        IDAT = 0x54414449,
        IEND = 0x444E4549,

        TRNS = 0x534E5274,
        GAMA = 0x414D4167,
        CHRM = 0x4D524863,
        SRGB = 0x42475273,
        ICCP = 0x50434369,
        TEXT = 0x74584574,
        ZTXT = 0x7458547A,
        ITXT = 0x74585469,
        BKGD = 0x44474B62,
        PHYS = 0x73594870,
        SBIT = 0x54494273,
        SPLT = 0x544C5073,
        HIST = 0x54534968,
        TIME = 0x454D4974,
    };

    enum class EColorType_PNG : uint8_t
    {
        GRAYSCALE        = 0,
        TRUE_COLOR       = 2,
        INDEXED          = 3,
        GRAYSCALE_ALPHA  = 4,
        TRUE_COLOR_ALPHA = 6,
    };

    enum class ERenderingIntent_PNG : uint8_t
    {
        PERCEPTUAL            = 0,
        RELATIVE_COLORIMETRIC = 1,
        SATURATION            = 2,
        ABSOLUTE_COLORIMETRIC = 3,
    };

    enum class EPhysicalUnit_PNG : uint8_t
    {
        UNKNOWN = 0,
        METER   = 1
    };

    struct FileChunkHeader_PNG
    {
        uint32_t dataSize;

        union
        {
            uint8_t chunkType[4];
            EChunkType_PNG chunkTypeEnum;
        };

        uint32_t crc;
    };

    struct FileChunkPNG_IHDR
    {
        int32_t width;
        int32_t height;
        uint8_t bitDepth;
        EColorType_PNG colorType;
        uint8_t compression;
        uint8_t filterMethod;
        uint8_t interlace;
    };

    struct FileChunkPNG_PLTE
    {
        std::vector<ColorRGB8u> palette;
    };

    struct FileChunkPNG_TRNS
    {
        EColorType_PNG colorType;

        union
        {
            uint16_t grayValue;
            ColorRGB16u rgbValue{};
            std::vector<uint8_t> paletteIndices;
        };

        ~FileChunkPNG_TRNS()
        {
            if (colorType == EColorType_PNG::INDEXED)
            {
                paletteIndices.~vector<uint8_t>();
            }
        }
    };

    struct FileChunkPNG_GAMA
    {
        uint32_t gamma;
    };

    struct FileChunkPNG_CHRM
    {
        uint32_t whitePointX;
        uint32_t whitePointY;
        uint32_t redPointX;
        uint32_t redPointY;
        uint32_t greenPointX;
        uint32_t greenPointY;
        uint32_t bluePointX;
        uint32_t bluePointY;
    };

    struct FileChunkPNG_SRGB
    {
        ERenderingIntent_PNG intent;
    };

    struct FileChunkPNG_ICCP
    {
        std::string profileName;
        uint8_t compressionMethod;
        std::vector<uint8_t> compressedProfile;
    };

    struct FileChunkPNG_TEXT
    {
        std::string keyword;
        std::string text;
    };

    struct FileChunkPNG_ZTXT
    {
        std::string keyword;
        uint8_t compressionMethod;
        std::vector<uint8_t> compressedText;
    };

    struct FileChunkPNG_ITXT
    {
        std::string keyword;
        uint8_t compressionFlag;
        uint8_t compressionMethod;
        std::string languageTag;
        std::string translatedKeyword;
        std::vector<uint8_t> text;
    };

    struct FileChunkPNG_BKGD
    {
        EColorType_PNG colorType;

        union
        {
            uint16_t grayValue = 0;
            ColorRGB16u rgbValue;
            uint8_t paletteIndex;
        };
    };

    struct FileChunkPNG_PHYS
    {
        uint32_t pixelPerUnitX;
        uint32_t pixelPerUnitY;
        EPhysicalUnit_PNG unit;
    };

    struct FileChunkPNG_SBIT
    {
        EColorType_PNG colorType;

        union
        {
            uint8_t grayValue = 0;
            ColorRGB8u rgbValue;

            struct
            {
                uint8_t gray;
                uint8_t alpha;
            } grayAlphaValue;

            ColorRGBA8u rgbaValue;
        };
    };

    struct PaletteEntry8_SPLT
    {
        ColorRGBA8u color;
        uint16_t frequency;
    };

    struct PaletteEntry16_SPLT
    {
        ColorRGBA16u color;
        uint16_t frequency;
    };

    struct FileChunkPNG_SPLT
    {
        std::string name;
        uint8_t sampleDepth;
        uint8_t* pEntries;
        uint32_t entryCount;

        [[nodiscard]] PaletteEntry8_SPLT* GetEntries8() const
        {
            return BitHelper::PointerCast<PaletteEntry8_SPLT>(pEntries);
        }

        [[nodiscard]] PaletteEntry16_SPLT* GetEntries16() const
        {
            return BitHelper::PointerCast<PaletteEntry16_SPLT>(pEntries);
        }
    };

    struct FileChunkPNG_HIST
    {
        FileChunkPNG_PLTE* pPLTE;
        std::vector<uint16_t> frequencies;
    };

    struct FileChunkPNG_TIME
    {
        uint16_t year;
        uint8_t month;
        uint8_t day;
        uint8_t hour;
        uint8_t minute;
        uint8_t second;
    };

#pragma pack(pop)

    class FileData_PNG : public FileData<FileHeader_PNG>
    {
        FileChunkPNG_IHDR m_ihdr;

        FileChunkPNG_PLTE* mp_plte = nullptr;
        FileChunkPNG_TRNS* mp_trns = nullptr;
        FileChunkPNG_GAMA* mp_gama = nullptr;
        FileChunkPNG_CHRM* mp_chrm = nullptr;
        FileChunkPNG_SRGB* mp_srgb = nullptr;
        FileChunkPNG_ICCP* mp_iccp = nullptr;
        FileChunkPNG_BKGD* mp_bkgd = nullptr;
        FileChunkPNG_PHYS* mp_phys = nullptr;
        FileChunkPNG_SBIT* mp_sbit = nullptr;
        FileChunkPNG_HIST* mp_hist = nullptr;
        FileChunkPNG_TIME* mp_time = nullptr;

        std::vector<FileChunkPNG_TEXT> m_text;
        std::vector<FileChunkPNG_ZTXT> m_ztxt;
        std::vector<FileChunkPNG_ITXT> m_itxt;
        std::vector<FileChunkPNG_SPLT> m_splt;

        // std::vector<FileChunkHeaderPNG> _IDAT;
        std::vector<FileChunkHeader_PNG> m_chunksHeader;

        bool Extract() override;

        bool CheckHeaderValid();

        static void ExtractChunkIHDR(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkPLTE(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkIDAT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkIEND(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkTRNS(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkGAMA(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkCHRM(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkSRGB(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkICCP(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkTEXT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkZTXT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkITXT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkBKGD(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkPHYS(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkSBIT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkSPLT(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkHIST(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        static void ExtractChunkTIME(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        using ChunkExtractFunc = void (*)(FileData_PNG& png_data, const uint8_t* data, uint32_t data_size);

        const std::map<EChunkType_PNG, ChunkExtractFunc> CHUNK_EXTRACT_FUNC_TABLE = {
            { EChunkType_PNG::IHDR, ExtractChunkIHDR },
            { EChunkType_PNG::PLTE, ExtractChunkPLTE },
            { EChunkType_PNG::IDAT, ExtractChunkIDAT },
            { EChunkType_PNG::IEND, ExtractChunkIEND },
            { EChunkType_PNG::TRNS, ExtractChunkTRNS },
            { EChunkType_PNG::GAMA, ExtractChunkGAMA },
            { EChunkType_PNG::CHRM, ExtractChunkCHRM },
            { EChunkType_PNG::SRGB, ExtractChunkSRGB },
            { EChunkType_PNG::ICCP, ExtractChunkICCP },
            { EChunkType_PNG::TEXT, ExtractChunkTEXT },
            { EChunkType_PNG::ZTXT, ExtractChunkZTXT },
            { EChunkType_PNG::ITXT, ExtractChunkITXT },
            { EChunkType_PNG::BKGD, ExtractChunkBKGD },
            { EChunkType_PNG::PHYS, ExtractChunkPHYS },
            { EChunkType_PNG::SBIT, ExtractChunkSBIT },
            { EChunkType_PNG::SPLT, ExtractChunkSPLT },
            { EChunkType_PNG::HIST, ExtractChunkHIST },
            { EChunkType_PNG::TIME, ExtractChunkTIME },
        };

    public:
        FileData_PNG() = default;

        ~FileData_PNG() override = default;

        uint32_t GetType() override { return static_cast<uint32_t>(EFileDataType::IMAGE); }
    };
} // namespace fm
