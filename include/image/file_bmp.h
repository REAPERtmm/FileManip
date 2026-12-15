#pragma once

#include <file/file_data.h>
#include <tool/color_helper.h>
#include <bitset>
#include <cmath>
#include <tool/bit_helper.h>

namespace fm
{
#pragma pack(push, 1)

    struct FileCOREHeader_BMP
    {
        int16_t width{ 0 };
        int16_t height{ 0 };
        uint16_t planes{ 0 };
        uint16_t bitsPerPixel{ 0 };
    };

    struct FileINFOv1Header_BMP
    {
        int32_t width{ 0 };
        int32_t height{ 0 };
        uint16_t planes{ 0 };
        uint16_t bitsPerPixel{ 0 };
        uint32_t compression{ 0 };
        uint32_t imageSize{ 0 };
        uint32_t pixelPerMeterX{ 0 };
        uint32_t pixelPerMeterY{ 0 };
        uint32_t numColorInPalette{ 0 };
        uint32_t numImportantColor{ 0 };
    };

    struct FileINFOv2Header_BMP
    {
        uint32_t redMask{ 0 };
        uint32_t greenMask{ 0 };
        uint32_t blueMask{ 0 };
    };

    struct FileINFOv3Header_BMP
    {
        uint32_t alphaMask{ 0 };
    };

    enum class EFileColorSpaceType_BMP : uint32_t
    {
        LCS_CALIBRATED_RGB      = 0x00000000,
        LCS_SRGB                = 0x73524742,
        LCS_WINDOWS_COLOR_SPACE = 0x57696E20,
        PROFILE_LINKED          = 0x4C494E4B,
        PROFILE_EMBEDDED        = 0x4D424544
    };

    enum class EFileIntent_BMP : uint32_t
    {
        UNKNOWN_INTENT          = 0,
        LCS_GM_BUSINESS         = 1,
        LCS_GM_GRAPHICS         = 2,
        LCS_GM_IMAGES           = 4,
        LCS_GM_ABS_COLORIMETRIC = 8
    };

    struct FileINFOv4Header_BMP
    {
        EFileColorSpaceType_BMP colorSpaceType = EFileColorSpaceType_BMP::LCS_CALIBRATED_RGB;
        uint32_t endpoints[3][3]{ { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
        uint32_t gammaRed{ 0 };
        uint32_t gammaGreen{ 0 };
        uint32_t gammaBlue{ 0 };
    };

    struct FileINFOv5Header_BMP
    {
        EFileIntent_BMP intent = EFileIntent_BMP::UNKNOWN_INTENT;
        uint32_t profileOffset{ 0 };
        uint32_t profileSize{ 0 };
        uint32_t reserved{ 0 };
    };

    struct FileINFOHeader_BMP
    {
        static constexpr uint32_t OFFSET_BY_VERSION[5] = { 40, 52, 56, 108, 124 };
        FileINFOv1Header_BMP infoV1{};
        FileINFOv2Header_BMP infoV2{};
        FileINFOv3Header_BMP infoV3{};
        FileINFOv4Header_BMP infoV4{};
        FileINFOv5Header_BMP infoV5{};
        uint8_t version{ 0 };
    };


    struct FileColorMap_BMP
    {
        uint8_t* pColorMap{ nullptr };
        uint8_t bytePerColor{ 0 };
        uint32_t numColor{ 0 };
    };

    struct FileICCProfile_BMP
    {
        union
        {
            uint8_t* pProfileData{ nullptr };
            char* pLinkedPath;
        };

        uint32_t profileDataSize{ 0 };
    };

    enum class EFileSignature_BMP : uint16_t
    {
        BM = 0x424D,
        BA = 0x4241,
        CI = 0x4349,
        CP = 0x4350,
        IC = 0x4943,
        PT = 0x5054
    };

    struct FileHeader_BMP
    {
        EFileSignature_BMP signature;
        uint32_t fileSize;
        uint16_t appSignature1;
        uint16_t appSignature2;
        uint32_t dataOffset;
        uint32_t headerSize;

        // DIB
        FileCOREHeader_BMP* pCoreHeader = nullptr;
        FileINFOHeader_BMP* pInfoHeader = nullptr;

        bool useMask     = false;
        uint32_t mask[4] = { 0, 0, 0, 0 };

        // color map
        FileColorMap_BMP colorMap;

        // ICC Profile
        FileICCProfile_BMP iccProfile;

        [[nodiscard]] uint32_t GetWidth() const;

        [[nodiscard]] uint32_t GetHeight() const;

        [[nodiscard]] uint16_t GetPlanes() const;

        [[nodiscard]] uint16_t GetBitsPerPixel() const;

        [[nodiscard]] bool IsCoreHeader() const;

        [[nodiscard]] uint8_t IsInfoHeader() const;
    };

#pragma pack(pop)

    class FileData_BMP : public FileData<FileHeader_BMP>
    {
        uint32_t m_bytesPerRow{ 0 };
        uint32_t m_usedBytesPerRow{ 0 };
        uint32_t m_dataSize{ 0 };
        uint8_t* mp_rawData{ nullptr };
        ColorBGRA8u* mp_pixels{ nullptr };

        uint64_t ExtractCoreHeader(uint64_t start);

        uint64_t ExtractInfoHeader(uint64_t start);

        uint64_t ExtractMask(uint64_t start);

        uint64_t ExtractColorMap(uint64_t start);

        uint64_t ExtractProfileICC(uint64_t start);

        void ExtractPixels(uint64_t start);

        void ExtractPixelsRLE4(uint64_t start);

        void ExtractPixelsRLE8(uint64_t start);

        void ExtractRawData(uint64_t start);

        void ConvertRawToPixelsColorMap() const;

        void ConvertRawToPixelsMask() const;

        void ConvertRawToPixels() const;

        [[nodiscard]] bool UseRLE4() const;

        [[nodiscard]] bool UseRLE8() const;

        static uint8_t ApplyMaskToPixel(uint32_t pixel, uint32_t mask);

    public:
        FileData_BMP() = default;

        ~FileData_BMP() override = default;

        bool Extract() override;

        uint32_t GetType() override;
    };
} // namespace fm
