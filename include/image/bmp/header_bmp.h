#pragma once

#include <cstdint>
#include <optional>

#include <file/stream/base_file.h>

namespace fm
{
#pragma pack(push, 1)

    struct HeaderCORE_BMP
    {
        int16_t width{ 0 };
        int16_t height{ 0 };
        uint16_t planes{ 0 };
        uint16_t bitsPerPixel{ 0 };
    };

    struct HeaderINFOv1_BMP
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

    struct HeaderINFOv2_BMP
    {
        uint32_t redMask{ 0 };
        uint32_t greenMask{ 0 };
        uint32_t blueMask{ 0 };
    };

    struct HeaderINFOv3_BMP
    {
        uint32_t alphaMask{ 0 };
    };

    enum class EColorSpaceType_BMP : uint32_t
    {
        LCS_CALIBRATED_RGB      = 0x00000000,
        LCS_SRGB                = 0x73524742,
        LCS_WINDOWS_COLOR_SPACE = 0x57696E20,
        PROFILE_LINKED          = 0x4C494E4B,
        PROFILE_EMBEDDED        = 0x4D424544
    };

    enum class EIntent_BMP : uint32_t
    {
        UNKNOWN_INTENT          = 0,
        LCS_GM_BUSINESS         = 1,
        LCS_GM_GRAPHICS         = 2,
        LCS_GM_IMAGES           = 4,
        LCS_GM_ABS_COLORIMETRIC = 8
    };

    struct HeaderINFOv4_BMP
    {
        EColorSpaceType_BMP colorSpaceType = EColorSpaceType_BMP::LCS_CALIBRATED_RGB;
        uint32_t endpoints[3][3]{ { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
        uint32_t gammaRed{ 0 };
        uint32_t gammaGreen{ 0 };
        uint32_t gammaBlue{ 0 };
    };

    struct HeaderINFOv5_BMP
    {
        EIntent_BMP intent = EIntent_BMP::UNKNOWN_INTENT;
        uint32_t profileOffset{ 0 };
        uint32_t profileSize{ 0 };
        uint32_t reserved{ 0 };
    };

    struct HeaderINFO_BMP
    {
        static constexpr uint32_t OFFSET_BY_VERSION[5] = { 40, 52, 56, 108, 124 };
        HeaderINFOv1_BMP infoV1{};
        HeaderINFOv2_BMP infoV2{};
        HeaderINFOv3_BMP infoV3{};
        HeaderINFOv4_BMP infoV4{};
        HeaderINFOv5_BMP infoV5{};
        uint8_t version{ 0 };
    };


    enum class ESignature_BMP : uint16_t
    {
        BM = 0x424D,
        BA = 0x4241,
        CI = 0x4349,
        CP = 0x4350,
        IC = 0x4943,
        PT = 0x5054
    };

    // Les 18 premiers octets du fichier, lus d'un bloc
    struct Preamble_BMP
    {
        ESignature_BMP signature = ESignature_BMP::BM;
        uint32_t fileSize{ 0 };
        uint16_t appSignature1{ 0 };
        uint16_t appSignature2{ 0 };
        uint32_t dataOffset{ 0 };
        uint32_t headerSize{ 0 };
    };

#pragma pack(pop)

    struct Header_BMP : Preamble_BMP
    {
        // DIB
        std::optional<HeaderCORE_BMP> coreHeader;
        std::optional<HeaderINFO_BMP> infoHeader;

        bool useMask     = false;
        uint32_t mask[4] = { 0, 0, 0, 0 };

        // Lit et valide l'en-tête, masques compris. seeker est placé juste après.
        EFileError Read(BaseFile& file, uint64_t& seeker);

        // Hauteur et largeur toujours positives, voir IsTopDown()
        [[nodiscard]] uint32_t GetWidth() const;

        [[nodiscard]] uint32_t GetHeight() const;

        [[nodiscard]] uint16_t GetPlanes() const;

        [[nodiscard]] uint16_t GetBitsPerPixel() const;

        [[nodiscard]] uint32_t GetCompression() const;

        // true si la première ligne du fichier est celle du haut (hauteur négative)
        [[nodiscard]] bool IsTopDown() const;

        [[nodiscard]] bool HasAlpha() const;

        [[nodiscard]] bool UseRLE4() const;

        [[nodiscard]] bool UseRLE8() const;

        [[nodiscard]] bool IsCoreHeader() const;

        // Version de l'en-tête INFO, 0 si c'est un en-tête CORE
        [[nodiscard]] uint8_t InfoHeaderVersion() const;

    private:
        EFileError ReadCore(BaseFile& file, uint64_t& seeker);

        EFileError ReadInfo(BaseFile& file, uint64_t& seeker);

        EFileError ReadMask(BaseFile& file, uint64_t& seeker);

        [[nodiscard]] EFileError CheckValid() const;
    };
} // namespace fm
